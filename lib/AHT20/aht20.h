#pragma once

#include "i2c_bus.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the AHT20 sensor on the selected I2C bus.
 *
 * Configures the port and checks that the sensor is calibrated before allowing
 * measurements.
 *
 * @param i2c_port I2C port used by the sensor.
 * @param address I2C address of the AHT20.
 * @return ESP_OK if the sensor is ready, or an ESP-IDF/I2C error.
 */
esp_err_t aht20_init(i2c_port_t i2c_port, uint8_t address);

/**
 * @brief Reads temperature and relative humidity from the AHT20.
 *
 * Starts a measurement, waits until the sensor finishes and validates the CRC
 * before returning the values.
 *
 * @param temperature Pointer where the temperature in degrees Celsius is stored.
 * @param humidity Pointer where the relative humidity percentage is stored.
 * @return ESP_OK if the reading is valid, or an error on I2C/CRC/arguments.
 */
esp_err_t aht20_read(float* temperature, float* humidity);

/**
 * @brief Performs a soft reset of the AHT20.
 *
 * After a reset, the sensor may need to be initialized again before taking new
 * measurements.
 *
 * @return ESP_OK if the command is sent correctly, or an I2C error.
 */
esp_err_t aht20_reset(void);

#ifdef __cplusplus
}
#endif
