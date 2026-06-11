#pragma once

#include "uart_bus.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the MH-Z19 module on the selected UART port.
 *
 * This function only stores the UART port used by the sensor. The electrical
 * and baud rate configuration must be done previously by uart_bus.
 *
 * @param uart_port UART port used by the MH-Z19.
 */
void mhz19_init(uart_port_t uart_port);

/**
 * @brief Reads the CO2 concentration measured by the MH-Z19.
 *
 * Sends the read command, receives a response frame and validates its checksum
 * before returning the value.
 *
 * @param co2 Pointer where the CO2 concentration in ppm is stored.
 * @return ESP_OK if the reading is valid, or an error on UART/checksum.
 */
esp_err_t mhz19_read(uint16_t* co2);

/**
 * @brief Runs the zero calibration command of the MH-Z19.
 *
 * It must only be called with the sensor stabilized in clean air, approximately
 * 400 ppm of CO2. Using it in other conditions may leave the sensor incorrectly
 * calibrated.
 *
 * @return ESP_OK if the command is sent correctly, or a UART error.
 */
esp_err_t mhz19_calibrate_zero(void);

/**
 * @brief Runs the span calibration command of the MH-Z19.
 *
 * The span value must match the reference concentration used during calibration.
 *
 * @param span Reference concentration in ppm.
 * @return ESP_OK if the command is sent correctly, or a UART error.
 */
esp_err_t mhz19_calibrate_span(uint16_t span);

#ifdef __cplusplus
}
#endif
