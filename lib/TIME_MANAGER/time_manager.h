#pragma once

#include <stdio.h>
#include <time.h>
#include "esp_sntp.h"
#include "esp_log.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char* timezone;
    const char* ntp_server;
    uint32_t sync_interval_ms;
    sntp_sync_mode_t sync_mode;
} time_manager_config_t;


/**
 * @brief Initializes SNTP time synchronization.
 *
 * Applies the configured timezone, NTP server, synchronization interval and
 * synchronization mode.
 *
 * @param config Pointer to the time manager configuration.
 * @return ESP_OK if the time manager is initialized, or ESP_ERR_INVALID_ARG.
 */
esp_err_t time_manager_init(const time_manager_config_t *config);

/**
 * @brief Gets the current local date and time as a formatted string.
 *
 * The returned format is ISO 8601-like: YYYY-MM-DDTHH:MM:SS+ZZZZ.
 *
 * @param buffer Destination buffer for the formatted date and time.
 * @param len Size of the destination buffer in bytes.
 * @return ESP_OK if the string is written, or an error if time is not ready.
 */
esp_err_t time_manager_get_datetime(char *buffer, size_t len);

/**
 * @brief Gets the current wall-clock time in microseconds.
 *
 * This value comes from gettimeofday(), so it may change if SNTP adjusts the
 * system clock.
 *
 * @return Current wall-clock timestamp in microseconds.
 */
int64_t time_manager_get_datetime_us(void);

/**
 * @brief Restarts the SNTP synchronization process.
 *
 * @return ESP_OK if the restart is requested, or an ESP-IDF/SNTP error.
 */
esp_err_t time_manager_restart_sync(void);

/**
 * @brief Changes the local timezone used to format timestamps.
 *
 * @param timezone POSIX timezone string.
 * @return ESP_OK if the timezone is applied, or ESP_ERR_INVALID_ARG/ESP_FAIL.
 */
esp_err_t time_manager_set_timezone(const char *timezone);

/**
 * @brief Changes the NTP server used by SNTP.
 *
 * @param server NTP server hostname or IP address.
 * @return ESP_OK if the server is accepted, or ESP_ERR_INVALID_ARG.
 */
esp_err_t time_manager_set_ntp_server(const char *server);

/**
 * @brief Changes the SNTP synchronization interval.
 *
 * @param interval_ms Synchronization interval in milliseconds.
 * @return ESP_OK if the interval is valid, or ESP_ERR_INVALID_ARG.
 */
esp_err_t time_manager_set_sync_interval(uint32_t interval_ms);

/**
 * @brief Changes the SNTP synchronization mode.
 *
 * @param mode SNTP synchronization mode.
 * @return ESP_OK if the mode is supported, or ESP_ERR_INVALID_ARG.
 */
esp_err_t time_manager_set_sync_mode(sntp_sync_mode_t mode);

/**
 * @brief Checks whether SNTP has completed at least one synchronization.
 *
 * @return true if time has been synchronized, false otherwise.
 */
bool time_manager_is_synchronized(void);

#ifdef __cplusplus
}
#endif
