#include "wifi_manager.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include <string.h>

#define WIFI_MAX_RETRY      5
#define WIFI_FAIL_BIT       BIT0
#define WIFI_CONNECTED_BIT  BIT1

static bool manual_disconnect = false;
static uint8_t wifi_retry = 0;
static const char* TAG = "WIFI_MANAGER";

static EventGroupHandle_t wifi_event_group = NULL;

wifi_status_t wifi_get_status(void){
    if (wifi_event_group == NULL){
        return WIFI_STATUS_DISCONNECTED;
    }

    EventBits_t bits = xEventGroupGetBits(wifi_event_group);

    if ((bits & WIFI_CONNECTED_BIT) != 0){
        return WIFI_STATUS_CONNECTED;
    } else if ((bits & WIFI_FAIL_BIT) != 0){
        return WIFI_STATUS_FAILED;
    }

    return WIFI_STATUS_DISCONNECTED;
}

/* Handles WiFi and IP events and updates the internal connection state. */
static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data){
    
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START){
        ESP_LOGI(TAG, "WiFi started, connecting...");
        esp_wifi_connect();

    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED){

        wifi_event_sta_disconnected_t *event = (wifi_event_sta_disconnected_t *)event_data;

        xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT);
        
        if (manual_disconnect){
            ESP_LOGI(TAG, "WiFi disconnected manually");
            return;
        }

        ESP_LOGW(TAG, "WiFi disconnected. reason = %d, rssi = %d", event->reason, event->rssi);

        if (wifi_retry < WIFI_MAX_RETRY) {
            ESP_LOGI(TAG, "Wifi reconnecting... attempt = %d/%d", wifi_retry, WIFI_MAX_RETRY);
            wifi_retry++;

            esp_wifi_connect();

        } else {
            ESP_LOGE(TAG, "Wifi reconnecting failed after %d attempts", WIFI_MAX_RETRY);
            xEventGroupSetBits(wifi_event_group, WIFI_FAIL_BIT);
        }

    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP){

        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        xEventGroupClearBits(wifi_event_group, WIFI_FAIL_BIT);
        xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));

        wifi_retry = 0;
    }
}

esp_err_t wifi_connect(void){
    if (wifi_event_group == NULL){
       return ESP_FAIL;
    }

    manual_disconnect = false;
    wifi_retry = 0;
    xEventGroupClearBits(wifi_event_group, WIFI_FAIL_BIT);
    return esp_wifi_connect();
}

esp_err_t wifi_disconnect(void){
    manual_disconnect = true;
    return esp_wifi_disconnect();
}

esp_err_t wifi_init(const char *ssid, const char *password){
    if (ssid == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    wifi_event_group = xEventGroupCreate();
    if (wifi_event_group == NULL) {
        return ESP_ERR_NO_MEM;
    }

    esp_err_t err = esp_netif_init();
    if (err != ESP_OK){
        return err;
    }

    err = esp_event_loop_create_default();
    if (err != ESP_OK){
        return err;
    }

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t wifi_init_config = WIFI_INIT_CONFIG_DEFAULT();
    err = esp_wifi_init(&wifi_init_config);
    if (err != ESP_OK){
        return err;
    }

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    err = esp_event_handler_instance_register(WIFI_EVENT,
                                        ESP_EVENT_ANY_ID,
                                        &wifi_event_handler,
                                        NULL,
                                        &instance_any_id);
    if (err != ESP_OK){
        return err;
    }

    err = esp_event_handler_instance_register(IP_EVENT,
                                        IP_EVENT_STA_GOT_IP,
                                        &wifi_event_handler,
                                        NULL,
                                        &instance_got_ip);
    if (err != ESP_OK){
        return err;
    }

    wifi_config_t wifi_config = {0};

    if (strlen(ssid) >= sizeof(wifi_config.sta.ssid)) {
        return ESP_ERR_INVALID_ARG;
    }

    if (strlen(password) >= sizeof(wifi_config.sta.password)) {
        return ESP_ERR_INVALID_ARG;
    }
    
    strncpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid));
    strncpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password));

    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    wifi_config.sta.failure_retry_cnt = WIFI_MAX_RETRY;

    err = esp_wifi_set_mode(WIFI_MODE_STA);
    if (err != ESP_OK){
        return err;
    }

    err = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    if (err != ESP_OK){
        return err;
    }

    err = esp_wifi_start();
    if (err != ESP_OK){
        return err;
    }


    return ESP_OK;
}

esp_err_t wifi_get_rssi(int* rssi){
  if (rssi == NULL){
    return ESP_ERR_INVALID_ARG;
  }

  if (wifi_get_status() != WIFI_STATUS_CONNECTED){
    return ESP_FAIL;
  }

  esp_err_t err = esp_wifi_sta_get_rssi(rssi);
  if (err != ESP_OK){
    return err;
  }

  return ESP_OK;
}

