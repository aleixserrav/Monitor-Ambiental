#pragma once

#include <stdint.h>
#include "driver/i2c.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize an ESP32 I2C port in master mode.
 *
 * @param i2c_num   I2C port number, e.g. I2C_NUM_0.
 * @param sda_io    GPIO used as SDA.
 * @param scl_io    GPIO used as SCL.
 * @param freq      I2C clock frequency in Hz, e.g. 100000 or 400000.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t i2c_master_init(i2c_port_t i2c_num,
                          uint8_t sda_io,
                          uint8_t scl_io,
                          uint32_t freq);

/**
 * @brief Initialize an ESP32 I2C port in slave mode.
 *
 * @param i2c_num       I2C port number, e.g. I2C_NUM_0.
 * @param sda_io        GPIO used as SDA.
 * @param scl_io        GPIO used as SCL.
 * @param slave_addr    7-bit slave address.
 * @param rx_buf_len    RX buffer length for slave mode.
 * @param tx_buf_len    TX buffer length for slave mode.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t i2c_slave_init(i2c_port_t i2c_num,
                         uint8_t sda_io,
                         uint8_t scl_io,
                         uint8_t slave_addr,
                         size_t rx_buf_len,
                         size_t tx_buf_len);

/**
 * @brief Read bytes from an I2C slave device.
 *
 * @param i2c_num       I2C port number.
 * @param slave_addr    7-bit I2C address of the slave device.
 * @param data_rd       Destination buffer.
 * @param size          Number of bytes to read.
 * @param timeout_ms    Timeout in milliseconds.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t i2c_master_read_slave(i2c_port_t i2c_num,
                                uint8_t slave_addr,
                                uint8_t *data_rd,
                                size_t size,
                                uint32_t timeout_ms);

/**
 * @brief Write bytes to an I2C slave device.
 *
 * @param i2c_num       I2C port number.
 * @param slave_addr    7-bit I2C address of the slave device.
 * @param data_wr       Data buffer to send.
 * @param size          Number of bytes to write.
 * @param timeout_ms    Timeout in milliseconds.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t i2c_master_write_slave(i2c_port_t i2c_num,
                                 uint8_t slave_addr,
                                 const uint8_t *data_wr,
                                 size_t size,
                                 uint32_t timeout_ms);

/**
 * @brief Read bytes from the I2C slave RX buffer.
 *
 * @param i2c_num       I2C port number configured in slave mode.
 * @param data_rd       Destination buffer.
 * @param size          Number of bytes to read.
 * @param timeout_ms    Timeout in milliseconds.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t i2c_slave_read(i2c_port_t i2c_num,
                         uint8_t* data_rd,
                         size_t size,
                         uint32_t timeout_ms);

/**
 * @brief Write bytes to the I2C slave TX buffer.
 *
 * @param i2c_num       I2C port number configured in slave mode.
 * @param data_wr       Data buffer to send.
 * @param size          Number of bytes to write.
 * @param timeout_ms    Timeout in milliseconds.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t i2c_slave_write(i2c_port_t i2c_num,
                          const uint8_t *data_wr,
                          size_t size,
                          uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif
