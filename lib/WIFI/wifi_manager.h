#pragma once

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief WiFi connection status reported by the WiFi manager.
 */
typedef enum {
    WIFI_STATUS_DISCONNECTED,   /**< WiFi is not connected. */
    WIFI_STATUS_CONNECTED,      /**< WiFi is connected and has an IP address. */
    WIFI_STATUS_FAILED          /**< WiFi connection failed after all retries. */
} wifi_status_t;

/**
 * @brief Initialize the ESP32 WiFi station and start the connection process.
 *
 * @param ssid      WiFi network SSID.
 * @param password  WiFi network password.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t wifi_init(const char *ssid, const char *password);

/**
 * @brief Start a WiFi connection attempt using the configured credentials.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t wifi_connect(void);

/**
 * @brief Disconnect from the current WiFi network.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t wifi_disconnect(void);

/**
 * @brief Get the current WiFi RSSI value.
 *
 * @param rssi  Pointer where the RSSI value will be stored.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t wifi_get_rssi(int* rssi);

/**
 * @brief Get the current WiFi connection status.
 *
 * @return Current WiFi status.
 */
wifi_status_t wifi_get_status(void);

#ifdef __cplusplus
}
#endif
