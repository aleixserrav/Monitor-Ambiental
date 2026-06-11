#include "i2c_bus.h"

#define I2C_ACK_CHECK_EN           0x1
#define I2C_READ_BIT               1
#define I2C_WRITE_BIT              0


esp_err_t i2c_master_init(i2c_port_t i2c_num,
                          uint8_t sda_io,
                          uint8_t scl_io,
                          uint32_t freq){

    i2c_config_t conf_master = {};
    conf_master.mode = I2C_MODE_MASTER;
    conf_master.sda_io_num = sda_io;
    conf_master.scl_io_num = scl_io;
    conf_master.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf_master.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf_master.master.clk_speed = freq;
    conf_master.clk_flags = 0;

    esp_err_t err = i2c_param_config(i2c_num, &conf_master);
    if (err != ESP_OK) return err;

    return i2c_driver_install(i2c_num, conf_master.mode, 0, 0, 0);
}

esp_err_t i2c_slave_init(i2c_port_t i2c_num,
                        uint8_t sda_io,
                        uint8_t scl_io,
                        uint8_t slave_addr,
                        size_t rx_buf_len,
                        size_t tx_buf_len){

    i2c_config_t conf_slave = {};
    conf_slave.mode = I2C_MODE_SLAVE;
    conf_slave.sda_io_num = sda_io;
    conf_slave.scl_io_num = scl_io;
    conf_slave.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf_slave.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf_slave.slave.addr_10bit_en = 0;
    conf_slave.slave.slave_addr = slave_addr;

    esp_err_t err = i2c_param_config(i2c_num, &conf_slave);
    if (err != ESP_OK) return err;

    return i2c_driver_install(i2c_num,
                            conf_slave.mode,
                            rx_buf_len,
                            tx_buf_len,
                            0);
}

esp_err_t i2c_master_read_slave(i2c_port_t i2c_num,
                                uint8_t slave_addr,
                                uint8_t* data_rd,
                                size_t size,
                                uint32_t timeout_ms){

    if (data_rd == NULL || size == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    esp_err_t err;
    err = i2c_master_start(cmd);
    if (err != ESP_OK) {
        i2c_cmd_link_delete(cmd);
        return err;
    }

    err = i2c_master_write_byte(cmd, (slave_addr << 1) | I2C_READ_BIT, I2C_ACK_CHECK_EN);
    if (err != ESP_OK) {
        i2c_cmd_link_delete(cmd);
        return err;
    }

    if (size > 1) {
        err = i2c_master_read(cmd, data_rd, size - 1, I2C_MASTER_ACK);
        if (err != ESP_OK) {
            i2c_cmd_link_delete(cmd);
            return err;
        }
    }

    err = i2c_master_read_byte(cmd, data_rd + size - 1, I2C_MASTER_NACK);
    if (err != ESP_OK) {
        i2c_cmd_link_delete(cmd);
        return err;
    }

    err = i2c_master_stop(cmd);
    if (err != ESP_OK) {
        i2c_cmd_link_delete(cmd);
        return err;
    }

    err = i2c_master_cmd_begin(i2c_num, cmd, pdMS_TO_TICKS(timeout_ms));
    i2c_cmd_link_delete(cmd);
    return err;
}

esp_err_t i2c_master_write_slave(i2c_port_t i2c_num,
                                 uint8_t slave_addr,
                                 const uint8_t* data_wr,
                                 size_t size,
                                 uint32_t timeout_ms){
    
    if (data_wr == NULL || size == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    esp_err_t err;
    err = i2c_master_start(cmd);
    if (err != ESP_OK) {
        i2c_cmd_link_delete(cmd);
        return err;
    }

    err = i2c_master_write_byte(cmd, (slave_addr << 1) | I2C_WRITE_BIT, I2C_ACK_CHECK_EN);
    if (err != ESP_OK) {
        i2c_cmd_link_delete(cmd);
        return err;
    }

    err = i2c_master_write(cmd, data_wr, size, I2C_ACK_CHECK_EN);
    if (err != ESP_OK) {
        i2c_cmd_link_delete(cmd);
        return err;
    }

    err = i2c_master_stop(cmd);
    if (err != ESP_OK) {
        i2c_cmd_link_delete(cmd);
        return err;
    }

    err = i2c_master_cmd_begin(i2c_num, cmd, pdMS_TO_TICKS(timeout_ms));
    i2c_cmd_link_delete(cmd);
    return err;
}


esp_err_t i2c_slave_read(i2c_port_t i2c_num,
                         uint8_t* data_rd,
                         size_t size,
                         uint32_t timeout_ms){
    
    if (data_rd == NULL || size == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    int bytes_read = i2c_slave_read_buffer(i2c_num, data_rd, size, pdMS_TO_TICKS(timeout_ms));

    if (bytes_read < 0 || bytes_read != (int)size) {
        return ESP_FAIL;
    }

    if (bytes_read == 0) {
        return ESP_ERR_TIMEOUT;
    }

    return ESP_OK;
}


esp_err_t i2c_slave_write(i2c_port_t i2c_num,
                          const uint8_t *data_wr,
                          size_t size,
                          uint32_t timeout_ms){

    if (data_wr == NULL || size == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    int bytes_written = i2c_slave_write_buffer(i2c_num, data_wr, size, pdMS_TO_TICKS(timeout_ms));

    if (bytes_written < 0 || bytes_written != (int)size) {
        return ESP_FAIL;
    }

    if (bytes_written == 0) {
        return ESP_ERR_TIMEOUT;
    }

    return ESP_OK;
}