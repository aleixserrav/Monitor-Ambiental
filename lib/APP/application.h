#pragma once

#include <stdint.h>
#include "esp_err.h"

/**
 * @brief Air quality state calculated from the latest sensor readings.
 */
typedef enum {
  AIR_QUALITY_OK = 0,
  AIR_QUALITY_WARNING,
  AIR_QUALITY_CRITICAL
} air_quality_t;

/**
 * @brief Initializes the application module.
 *
 * Configures the status LEDs, creates the internal synchronization resources
 * and loads the persisted threshold configuration from NVM. If the stored
 * thresholds are not valid, default values are used.
 *
 * @return ESP_OK if the module is initialized correctly, ESP_FAIL otherwise.
 */
esp_err_t app_init(void);

/**
 * @brief Updates the status LEDs according to the current air quality state.
 *
 * Only one LED is enabled at a time.
 *
 * @param air_quality Air quality state to display.
 */
void app_set_status_leds(air_quality_t air_quality);

/**
 * @brief Calculates the air quality state from temperature, humidity and CO2.
 *
 * The function compares the readings with the active thresholds and returns
 * the most critical resulting state.
 *
 * @param temperature Ambient temperature in degrees Celsius.
 * @param humidity Relative humidity in percent.
 * @param co2 CO2 concentration in ppm.
 *
 * @return Calculated air quality state.
 */
air_quality_t app_get_air_quality(float temperature, float humidity, uint16_t co2);

/**
 * @brief FreeRTOS task that processes incoming MQTT configuration messages.
 *
 * The task parses threshold updates, applies valid values in real time and
 * stores pending changes in NVM when the write policy allows it.
 *
 * @param pvParameters FreeRTOS task parameter, not used.
 */
void vTask_mqtt_message_processing(void* pvParameters);
