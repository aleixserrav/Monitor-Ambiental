
#include "application.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "tiny_json.h"
#include "mqtt_manager.h"
#include "nvm.h"
#include "board.h"
#include <math.h>

#define NVM_WRITE_DELAY_US       (12LL * 60LL * 60LL * 1000000LL)
#define NVM_WRITE_RETRY_DELAY_US (60LL * 1000000LL)
#define NVM_THRESHOLDS_KEY       "thresholds"

typedef struct {
  float temperature_warning_threshold;
  float temperature_critical_threshold;
  float humidity_warning_threshold;
  float humidity_critical_threshold;
  uint16_t co2_warning_threshold;
  uint16_t co2_critical_threshold;
} air_parameters_threshold_t;

static air_parameters_threshold_t thresholds;
static const char* TAG = "APPLICATION";
static SemaphoreHandle_t thresholds_mutex = NULL;


/* Reads a floating-point threshold from the received JSON configuration. */
static bool parse_threshold_float(const json_t* json_tree, float* out_threshold, const char* property_name){

  const json_t* json_property = json_getProperty(json_tree, property_name);

  if (json_property == NULL || json_getType(json_property) != JSON_REAL){
    ESP_LOGW(TAG, "Error parsing %s", property_name);
    return false;
  }

  *out_threshold = json_getReal(json_property);

  return true;
}                                                       

/* Reads an unsigned 16-bit threshold from the received JSON configuration. */
static bool parse_threshold_uint16(const json_t* json_tree, uint16_t* out_threshold, const char* property_name){
  const json_t* json_property = json_getProperty(json_tree, property_name);

  if (json_property == NULL || json_getType(json_property) != JSON_INTEGER){
    ESP_LOGW(TAG, "Error parsing %s", property_name);
    return false;
  }

  int64_t value = json_getInteger(json_property);

  if (value < 0 || value > UINT16_MAX){
    ESP_LOGW(TAG, "Error parsing %s", property_name);
    return false;
  }

  *out_threshold = (uint16_t)value;

  return true;
}                                                   

/* Checks that all thresholds are finite, ordered and inside expected ranges. */
static bool validate_thresholds(const air_parameters_threshold_t* cfg){
  if (cfg == NULL) {
    return false;
  }

  if ((!isfinite(cfg->temperature_warning_threshold)) ||
      (!isfinite(cfg->temperature_critical_threshold)) ||
      (!isfinite(cfg->humidity_warning_threshold)) ||
      (!isfinite(cfg->humidity_critical_threshold))) {
    return false;
  }

  if (cfg->temperature_warning_threshold >= cfg->temperature_critical_threshold) {
    return false;
  }

  if (cfg->humidity_warning_threshold >= cfg->humidity_critical_threshold) {
    return false;
  }

  if (cfg->co2_warning_threshold >= cfg->co2_critical_threshold) {
    return false;
  }

  if ((cfg->temperature_warning_threshold < -40.0f) ||
       cfg->temperature_critical_threshold > 70.0f){
    return false;
  }

  if ((cfg->humidity_warning_threshold < 0.0f) ||
      (cfg->humidity_critical_threshold > 100.0f)){
    return false;
  }

  if (cfg->co2_critical_threshold > 10000U) {
    return false;
  }

  return true;
}

/* Applies a new threshold configuration while protecting the shared state. */
static bool update_thresholds(const air_parameters_threshold_t* new_thresholds){
  if (new_thresholds == NULL){
    return false;
  }

  if (xSemaphoreTake(thresholds_mutex, pdMS_TO_TICKS(10)) == pdTRUE){
    if (new_thresholds->temperature_warning_threshold == thresholds.temperature_warning_threshold &&
      new_thresholds->temperature_critical_threshold == thresholds.temperature_critical_threshold &&
      new_thresholds->humidity_warning_threshold == thresholds.humidity_warning_threshold &&
      new_thresholds->humidity_critical_threshold == thresholds.humidity_critical_threshold &&
      new_thresholds->co2_warning_threshold == thresholds.co2_warning_threshold &&
      new_thresholds->co2_critical_threshold == thresholds.co2_critical_threshold){

        xSemaphoreGive(thresholds_mutex);
        return false;
    }

    thresholds = *new_thresholds;
    xSemaphoreGive(thresholds_mutex);

  } else {
    return false;
  }
  
  return true;
}

/* Parses an MQTT payload into a complete threshold configuration. */
static bool parse_message(mqtt_message_t* message, air_parameters_threshold_t* new_thresholds){
    if (message == NULL || new_thresholds == NULL){
      return false;
    }

    bool valid_message = true;
    json_t mem[16];

    const json_t* json = json_create(message->payload, mem, 16);
    if (!json){
      ESP_LOGW(TAG, "Error parsing payload");
      return false;
    }

    if (!parse_threshold_float(json, &new_thresholds->temperature_warning_threshold, "temp_warning")){
      valid_message = false;
    }

    if (!parse_threshold_float(json, &new_thresholds->temperature_critical_threshold, "temp_critical")){
      valid_message = false;
    }

    if (!parse_threshold_float(json, &new_thresholds->humidity_warning_threshold, "humidity_warning")){
      valid_message = false;
    }

    if (!parse_threshold_float(json, &new_thresholds->humidity_critical_threshold, "humidity_critical")){
      valid_message = false;
    }

    if (!parse_threshold_uint16(json, &new_thresholds->co2_warning_threshold, "co2_warning")){
      valid_message = false;
    }

    if (!parse_threshold_uint16(json, &new_thresholds->co2_critical_threshold, "co2_critical")){
      valid_message = false;
    }


    return valid_message;
}


esp_err_t app_init(void){
  gpio_config_t io_config = {};
  io_config.pin_bit_mask =
    (1ULL << GREEN_LED) |
    (1ULL << YELLOW_LED) |
    (1ULL << RED_LED);
  io_config.mode = GPIO_MODE_OUTPUT;
  io_config.intr_type = GPIO_INTR_DISABLE;
  io_config.pull_up_en = GPIO_PULLUP_DISABLE;
  io_config.pull_down_en = GPIO_PULLDOWN_DISABLE;

  thresholds_mutex = xSemaphoreCreateMutex();
  if (thresholds_mutex == NULL){
    ESP_LOGE(TAG, "Error creating thresholds_mutex");
    return ESP_FAIL;
  }

  esp_err_t err = gpio_config(&io_config);
  if (err != ESP_OK){
    return err;
  }

  err = nvm_read(NVM_THRESHOLDS_KEY, &thresholds, sizeof(thresholds));
  if (err != ESP_OK || !validate_thresholds(&thresholds)){
    thresholds.temperature_warning_threshold = 28.0f;
    thresholds.temperature_critical_threshold = 35.0f;
    thresholds.humidity_warning_threshold = 60.0f;
    thresholds.humidity_critical_threshold = 70.0f;
    thresholds.co2_warning_threshold = 1000;
    thresholds.co2_critical_threshold = 1500;
  }  
  
  return ESP_OK;
}

void app_set_status_leds(air_quality_t air_quality){
  if (air_quality == AIR_QUALITY_CRITICAL){
    gpio_set_level((gpio_num_t) RED_LED, 1);
    gpio_set_level((gpio_num_t) YELLOW_LED, 0);
    gpio_set_level((gpio_num_t) GREEN_LED, 0);

  } else if (air_quality == AIR_QUALITY_WARNING){
    gpio_set_level((gpio_num_t) RED_LED, 0);
    gpio_set_level((gpio_num_t) YELLOW_LED, 1);
    gpio_set_level((gpio_num_t) GREEN_LED, 0);

  } else {
    gpio_set_level((gpio_num_t) RED_LED, 0);
    gpio_set_level((gpio_num_t) YELLOW_LED, 0);
    gpio_set_level((gpio_num_t) GREEN_LED, 1);
  }
}

air_quality_t app_get_air_quality(float temperature, float humidity, uint16_t co2){
  if (xSemaphoreTake(thresholds_mutex, pdMS_TO_TICKS(10)) == pdTRUE){
    
    if (temperature >= thresholds.temperature_critical_threshold ||
      humidity >= thresholds.humidity_critical_threshold ||
      co2 >= thresholds.co2_critical_threshold){

        xSemaphoreGive(thresholds_mutex);
        return AIR_QUALITY_CRITICAL;

    } else if (temperature >= thresholds.temperature_warning_threshold ||
               humidity >= thresholds.humidity_warning_threshold ||
               co2 >= thresholds.co2_warning_threshold){

        xSemaphoreGive(thresholds_mutex);
        return AIR_QUALITY_WARNING;

    } else {
      xSemaphoreGive(thresholds_mutex);
      return AIR_QUALITY_OK;
    }

  } else {
    ESP_LOGW(TAG, "Could not take thresholds mutex");
    return AIR_QUALITY_WARNING;
  }
  
}

void vTask_mqtt_message_processing(void* pvParameters){
  (void)pvParameters;
  mqtt_message_t message = {};
  bool first_nvm_write = true;
  bool pending_nvm_write = false;
  int64_t last_write_us = 0;
  int64_t last_nvm_write_attempt_us = 0;

  while(1){
    if (mqtt_message_received(&message) == true){
      air_parameters_threshold_t new_thresholds = {};

      if (parse_message(&message, &new_thresholds) && validate_thresholds(&new_thresholds)){
        if (update_thresholds(&new_thresholds)){
          pending_nvm_write = true;
        }
      }    
    }

    // Store pending threshold changes in NVM when the write policy allows it.
    const int64_t now = esp_timer_get_time();
    bool time_elapsed = (now - last_write_us )>= NVM_WRITE_DELAY_US;
    bool retry_elapsed = (last_nvm_write_attempt_us == 0) ||
                         (now - last_nvm_write_attempt_us) >= NVM_WRITE_RETRY_DELAY_US;
    esp_err_t err = ESP_FAIL;

    if (pending_nvm_write && (first_nvm_write || time_elapsed) && retry_elapsed){
      last_nvm_write_attempt_us = now;

      air_parameters_threshold_t thresholds_cpy = {};
      bool semaphore_taken = false;
      if (xSemaphoreTake(thresholds_mutex, pdMS_TO_TICKS(10)) == pdTRUE){
        thresholds_cpy = thresholds;
        semaphore_taken = true;
        xSemaphoreGive(thresholds_mutex);
      } else {
        err = ESP_FAIL;
      }

      if (semaphore_taken){
        err = nvm_write(NVM_THRESHOLDS_KEY, &thresholds_cpy, sizeof(thresholds_cpy));
      } 

      if (err == ESP_OK){
        pending_nvm_write = false;
        first_nvm_write = false;
        last_write_us = now;
        ESP_LOGI(TAG, "Thresholds written to NVM!");
      } else {
        ESP_LOGW(TAG, "NVM write failed: %s", esp_err_to_name(err));
      }
    }

    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
