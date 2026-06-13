#include "application.h"
#include "aht20.h"
#include "mhz19.h"
#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "time_manager.h"
#include "screen.h"
#include "secrets.h"
#include "nvm.h"
#include "board.h"
#include <ESPfuscate.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>

#define SENSORS_READ_PERIOD_MS      60000U
#define DEFAULT_STACK_SIZE          2048
#define WIFI_RECONNECT_TIMEOUT_MS   300000U


static const char* TAG = "MAIN";

static esp_err_t create_tasks(void);


extern "C" void app_main(void){
  esp_log_level_set("*", ESP_LOG_INFO);
  ESP_ERROR_CHECK(i2c_master_init(I2C_NUM_0, I2C_SDA, I2C_SCL, I2C_FREQ));
  ESP_ERROR_CHECK(uart_bus_init(
              UART_NUM_1,
              UART_TX,
              UART_RX,
              UART_BAUD_RATE,
              UART_RX_BUFFER_SIZE,
              UART_TX_BUFFER_SIZE));
            
  esp_err_t err = screen_init(I2C_NUM_0, SCREEN_I2C_ADDRESS);
  if (err != ESP_OK){
    ESP_LOGW(TAG, "Error initializing OLED screen. Error = %s", esp_err_to_name(err));
  }

  err = nvm_init();
  if (err != ESP_OK){
    ESP_LOGW(TAG, "Error initializing NVM. Error = %s", esp_err_to_name(err));
  }

  err = aht20_init(I2C_NUM_0, AHT20_I2C_ADDRESS);
  if (err != ESP_OK){
    ESP_LOGW(TAG, "Error initializing AHT20 sensor. Error = %s", esp_err_to_name(err));
  }

  auto ssid_buf = OBF(WIFI_SSID).decrypt_str();
  auto wifi_pass_buf = OBF(WIFI_PASSWORD).decrypt_str(); 

  err = wifi_init(ssid_buf.char_data(), wifi_pass_buf.char_data());
  if (err != ESP_OK){
    ESP_LOGW(TAG, "Error initializing WiFi. Error = %s", esp_err_to_name(err));
  }

  mhz19_init(UART_NUM_1);
  ESP_ERROR_CHECK(app_init());
  ESP_ERROR_CHECK(create_tasks());
}


/* Reads the latest temperature, humidity and CO2 samples from the sensors. */
static esp_err_t read_sensors(float* temperature, float* humidity, uint16_t* co2){
  esp_err_t final_err = ESP_OK;

  esp_err_t err = aht20_read(temperature, humidity);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "Error reading AHT20 sensor, err = %s", esp_err_to_name(err));
    final_err = err;
  }

  err = mhz19_read(co2);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "Error reaading MH-Z19 sensor, err = %s", esp_err_to_name(err));
    final_err = err;
  }

  if (final_err == ESP_OK) {
    ESP_LOGI(TAG, "temperature=%.02f, humidity=%.02f, co2=%u", *temperature, *humidity, *co2);
  }

  return final_err;
}

/* Builds and publishes the environmental status payload through MQTT. */
static bool publish_data(float temperature, float humidity, uint16_t co2, air_quality_t quality){
    
    const char* air_quality_s = (quality == AIR_QUALITY_CRITICAL) ? "CRITICAL" :
                                (quality == AIR_QUALITY_WARNING) ? "WARNING" : "OK";

    // Read WiFi RSSI when the station is connected.
    int rssi = 0;
    esp_err_t err = wifi_get_rssi(&rssi);
    if (err != ESP_OK){
      ESP_LOGW(TAG, "Error reading RSSI, err = %s", esp_err_to_name(err));
    }

    // Get the local timestamp if SNTP synchronization is ready.
    char timestamp[64] = "UNSYNCHRONIZED";
    err = time_manager_get_datetime(timestamp, sizeof(timestamp));
    if (err != ESP_OK){
      ESP_LOGW(TAG, "Error getting local datetime, err = %s", esp_err_to_name(err));
    }

    // Build the JSON state message sent to the MQTT broker.
    char payload[256];
    int written = snprintf(payload, sizeof(payload),
      "{\"temperature\":%.2f,"
      "\"humidity\":%.2f,"
      "\"co2\":%d,"
      "\"timestamp\":\"%s\","
      "\"air_quality\":\"%s\","
      "\"rssi\":%d"
      "}", temperature, humidity, co2, timestamp, air_quality_s, rssi);

    if ((written >= 0) && ((size_t)written < sizeof(payload))){
      if (!mqtt_publish(payload, false, 0)){
        ESP_LOGW(TAG, "Error publishing MQTT message");
        return false;
      }
    } else {
      return false;
    }

    return true;
}

/* Updates the OLED screen with the latest environmental readings. */
static void update_screen(float temperature, float humidity, uint16_t co2){
  char msg[32];
  snprintf(msg, sizeof(msg), "TEMP: %.1fC      ", temperature);
  screen_draw_text(0, 0, msg, strlen(msg));

  snprintf(msg, sizeof(msg), "HUM: %.1f%%     ", humidity);
  screen_draw_text(0, 23, msg, strlen(msg));

  snprintf(msg, sizeof(msg), "CO2: %u     ", co2);
  screen_draw_text(0, 46, msg, strlen(msg));
}



/* Periodic task that reads sensors, updates local outputs and publishes data. */
static void vTask_loop(void* pvParameters){
  (void)pvParameters;
  float temperature = 0.0f;
  float humidity = 0.0f;
  uint16_t co2 = 0;
  TickType_t last_tick = 0;

  while(1){
    TickType_t now = xTaskGetTickCount();

    // Run the sensing cycle every 60 seconds.
    if (last_tick == 0 || (now - last_tick >= pdMS_TO_TICKS(SENSORS_READ_PERIOD_MS))){

      if (read_sensors(&temperature, &humidity, &co2) != ESP_OK){
        ESP_LOGW(TAG, "Error reading sensors");
      }

      air_quality_t air_quality = app_get_air_quality(temperature, humidity, co2);
      update_screen(temperature, humidity, co2);
      app_set_status_leds(air_quality); 

      if (!publish_data(temperature, humidity, co2, air_quality)){
        ESP_LOGW(TAG, "Error publishing data to MQTT");
      }      
      
      last_tick = xTaskGetTickCount();
    }    

    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

/* Handles WiFi reconnection and starts network-dependent services. */
static void vTask_Wifi_handler(void *pvParameters){
  (void)pvParameters;
  esp_err_t err;
  bool network_services_initialized = false;
  bool services_ok = true;

  while(1){
    wifi_status_t status = wifi_get_status();
    if (status == WIFI_STATUS_FAILED){

      err = wifi_disconnect();
      if (err != ESP_OK) {
        ESP_LOGW("WIFI_TASK", "wifi_disconnect failed: %s", esp_err_to_name(err));
      }

      vTaskDelay(pdMS_TO_TICKS(WIFI_RECONNECT_TIMEOUT_MS));

      err = wifi_connect();
      if (err != ESP_OK) {
        ESP_LOGW("WIFI_TASK", "wifi_connect failed: %s", esp_err_to_name(err));
      }     
    }

    if((status == WIFI_STATUS_CONNECTED) && (network_services_initialized == false)){
      
      services_ok = true;
      time_manager_config_t time_config;
      time_config.timezone = "CET-1CEST,M3.5.0/2,M10.5.0/3";
      time_config.ntp_server = "pool.ntp.org";
      time_config.sync_interval_ms = 3600000;
      time_config.sync_mode = SNTP_SYNC_MODE_IMMED;

      err = time_manager_init(&time_config);
      if (err != ESP_OK){
        ESP_LOGW("WIFI_TASK", "time manager initialization failed: %s", esp_err_to_name(err));
        services_ok = false;
      } 

      
      auto user_buf = OBF(MQTT_USER).decrypt_str();
      auto mqtt_pass_buf = OBF(MQTT_PASSWORD).decrypt_str();
      auto mqtt_host_buf = OBF(MQTT_HOST).decrypt_str();

      mqtt_manager_config_t mqtt_config;
      mqtt_config.host = mqtt_host_buf.char_data();
      mqtt_config.port = MQTT_PORT;
      mqtt_config.client_id = MQTT_CLIENT_ID;
      mqtt_config.username = user_buf.char_data();
      mqtt_config.password = mqtt_pass_buf.char_data();
      mqtt_config.keepalive = 120;
      mqtt_config.buffer_size = 512;

      err = mqtt_init(&mqtt_config);
      if (err != ESP_OK){
        ESP_LOGW("WIFI_TASK", "mqtt initialization failed: %s", esp_err_to_name(err));
        services_ok = false;
      } 

      if (services_ok == true){
        network_services_initialized = true;
      }
    }

    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

/* Creates the FreeRTOS tasks used by the application. */
static esp_err_t create_tasks(void){
  BaseType_t ret;
  ret = xTaskCreatePinnedToCore(vTask_loop, "Loop", 4096, NULL, 5, NULL, 0);
  if (ret != pdPASS){
    return ESP_FAIL;
  }
  
  ret = xTaskCreatePinnedToCore(vTask_Wifi_handler, "WIFI handler", DEFAULT_STACK_SIZE, NULL, 4, NULL, 1);
  if (ret != pdPASS){
    return ESP_FAIL;
  }
  
  ret = xTaskCreatePinnedToCore(vTask_mqtt_message_processing, "MQTT message process", 4096, NULL, 4, NULL, 1);
  if (ret != pdPASS){
    return ESP_FAIL;
  }
  
  return ESP_OK;
}
