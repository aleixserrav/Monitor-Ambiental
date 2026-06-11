#include "aht20.h"

#define AHT20_CMD_INIT             0xBE
#define AHT20_CMD_GET_STATUS       0x71
#define AHT20_CMD_TRIGGER_MEASURE  0xAC
#define AHT20_CMD_SOFT_RESET       0xBA
#define AHT20_MAX_ATTEMPTS         5U
#define I2C_TIMEOUT                1000U

typedef struct {
    i2c_port_t i2c_port;
    uint8_t i2c_address;
    bool calibrated;
    bool initialized;
} aht20_t;


static aht20_t aht20;

esp_err_t aht20_init(i2c_port_t i2c_port, uint8_t address){
    esp_err_t err;

    aht20.i2c_port = i2c_port;
    aht20.i2c_address = address;
    aht20.calibrated = false;
    aht20.initialized = false;

    vTaskDelay(pdMS_TO_TICKS(40));

    const uint8_t init_cmd[] = {AHT20_CMD_INIT, 0x08, 0x00};
    err = i2c_master_write_slave(i2c_port, address, init_cmd, sizeof(init_cmd), I2C_TIMEOUT);
    if (err != ESP_OK)  return err;

    uint8_t cmd = AHT20_CMD_GET_STATUS;
    err = i2c_master_write_slave(i2c_port, address, &cmd, 1, I2C_TIMEOUT);
    if (err != ESP_OK)  return err;

    uint8_t status = 0;
    err = i2c_master_read_slave(i2c_port, address, &status, 1, I2C_TIMEOUT);
    if (err != ESP_OK)  return err;

    aht20.calibrated = (status >> 3) & 0x01;
    if (aht20.calibrated == false){
        err = i2c_master_write_slave(i2c_port, address, init_cmd, sizeof(init_cmd), I2C_TIMEOUT);
        if (err != ESP_OK)  return err;

        vTaskDelay(pdMS_TO_TICKS(10));

        err = i2c_master_write_slave(i2c_port, address, &cmd, 1, I2C_TIMEOUT);
        if (err != ESP_OK)  return err;

        err = i2c_master_read_slave(i2c_port, address, &status, 1, I2C_TIMEOUT);
        if (err != ESP_OK)  return err;

        aht20.calibrated = (status >> 3) & 0x01;

        if (aht20.calibrated == false) return ESP_FAIL;
    }

    aht20.initialized = true;
    return ESP_OK;
}

/* Calculates the CRC-8 used by the AHT20 to validate measurement frames. */
static uint8_t aht20_crc8(const uint8_t *data, size_t len){
    uint8_t crc = 0xFF;

    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];

        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x31;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}

esp_err_t aht20_read(float* temperature, float* humidity){
    if (!aht20.initialized || temperature == NULL || humidity == NULL){
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t err;
    bool can_read = false;
    uint8_t attempt = 0;
    uint8_t rx_data[7] = {0};

    const uint8_t read_cmd[] = {AHT20_CMD_TRIGGER_MEASURE, 0x33, 0x00};
    err = i2c_master_write_slave(aht20.i2c_port, aht20.i2c_address, read_cmd, sizeof(read_cmd), I2C_TIMEOUT);
    if (err != ESP_OK)  return err;

    while(!can_read && attempt < AHT20_MAX_ATTEMPTS){
        attempt++;
        vTaskDelay(pdMS_TO_TICKS(80));
        
        err = i2c_master_read_slave(aht20.i2c_port, aht20.i2c_address, rx_data, sizeof(rx_data), I2C_TIMEOUT);
        if (err != ESP_OK)  return err;

        uint8_t status = rx_data[0];
        can_read = ((status & 0x80) == 0);
    }

    if (attempt >= AHT20_MAX_ATTEMPTS && !can_read) return ESP_FAIL;
    
    if (rx_data[6] != aht20_crc8(rx_data, 6)) return ESP_FAIL;

    const uint32_t raw_humidity = ((uint32_t)rx_data[1] << 12) |
                            ((uint32_t)rx_data[2] << 4)  |
                            ((uint32_t)rx_data[3] >> 4);

    const uint32_t raw_temperature = (((uint32_t)rx_data[3] & 0x0F) << 16) |
                               ((uint32_t)rx_data[4] << 8) |
                               ((uint32_t)rx_data[5]);
    
    *temperature = (float)(raw_temperature / 1048576.0f * 200.0f - 50.0f);
    *humidity = ((float)raw_humidity / 1048576.0f * 100.0f);

    return ESP_OK;
}

esp_err_t aht20_reset(void){
    if (!aht20.initialized){
        return ESP_FAIL;
    }

    uint8_t cmd = AHT20_CMD_SOFT_RESET;
    
    esp_err_t err = i2c_master_write_slave(aht20.i2c_port, aht20.i2c_address, &cmd, 1, I2C_TIMEOUT);
    if (err != ESP_OK)  return err;

    vTaskDelay(pdMS_TO_TICKS(20));

    return ESP_OK;
}
