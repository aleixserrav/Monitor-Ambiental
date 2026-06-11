#pragma once

#include "driver/uart.h"
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize an ESP32 UART port.
 *
 * @param port              UART port number, e.g. UART_NUM_1.
 * @param tx_pin            GPIO used as TX.
 * @param rx_pin            GPIO used as RX.
 * @param baud_rate         UART baud rate, e.g. 9600.
 * @param rx_buffer_size    RX driver buffer size in bytes.
 * @param tx_buffer_size    TX driver buffer size in bytes.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t uart_bus_init(uart_port_t port,
                        int tx_pin,
                        int rx_pin,
                        int baud_rate,
                        int rx_buffer_size,
                        int tx_buffer_size);

/**
 * @brief Write bytes to a UART port.
 *
 * @param port    UART port number.
 * @param data    Data buffer to send.
 * @param len     Number of bytes to write.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t uart_bus_write(uart_port_t port,
                         const uint8_t* data,
                         size_t len);

/**
 * @brief Read bytes from a UART port.
 *
 * @param port          UART port number.
 * @param data          Destination buffer.
 * @param len           Number of bytes to read.
 * @param timeout_ms    Timeout in milliseconds.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t uart_bus_read(uart_port_t port,
                        uint8_t* data,
                        size_t len,
                        uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif
