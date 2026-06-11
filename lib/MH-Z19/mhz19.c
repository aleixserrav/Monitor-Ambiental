#include "mhz19.h"

#define STARTING_BYTE            0xFF
#define SENSOR_NUM               0x1
#define CMD_GAS_CONCENTRATION    0x86
#define CMD_CALIBRATE_ZERO       0x87
#define CMD_CALIBRATE_SPAN       0x88
#define CV_GAS_READING           0x79
#define CV_CALIBRATE_ZERO        0x78

typedef struct {
    uart_port_t uart_port;
    bool initialized;
} mhz19_t;

static mhz19_t mhz19;



void mhz19_init(uart_port_t uart_port){
    mhz19.uart_port = uart_port;
    mhz19.initialized = true;
}

/* Calculates the checksum defined by the MH-Z19 protocol for 9-byte frames. */
static uint8_t mhz19_checksum(const uint8_t packet[9]) {
    uint8_t sum = 0;
    for (uint8_t i = 1; i < 8; i++) sum += packet[i];
    return (uint8_t)(0xFF - sum + 1);
}

esp_err_t mhz19_read(uint16_t* co2){
    if (!mhz19.initialized || co2 == NULL) return ESP_ERR_INVALID_ARG;

    uint8_t uart_tx[9] = {STARTING_BYTE,
                      SENSOR_NUM,
                      CMD_GAS_CONCENTRATION,
                      0x00,
                      0x00,
                      0x00,
                      0x00,
                      0x00,
                      CV_GAS_READING};

    esp_err_t err;
    err = uart_bus_write(mhz19.uart_port, uart_tx, sizeof(uart_tx));
    if (err != ESP_OK) return err;

    uint8_t uart_rx[9] = {0};
    err = uart_bus_read(mhz19.uart_port, uart_rx, sizeof(uart_rx), 1000);
    if (err != ESP_OK) return err;

    if (uart_rx[0] != 0xFF || uart_rx[1] != CMD_GAS_CONCENTRATION || uart_rx[8] != mhz19_checksum(uart_rx)){
        return ESP_FAIL;
    }

    *co2 = uart_rx[3] + 256 * uart_rx[2];

    return ESP_OK;
}



esp_err_t mhz19_calibrate_zero(void){
    if (!mhz19.initialized) return ESP_FAIL;

    uint8_t uart_tx[9] = {STARTING_BYTE,
                      SENSOR_NUM,
                      CMD_CALIBRATE_ZERO,
                      0x00,
                      0x00,
                      0x00,
                      0x00,
                      0x00,
                      CV_CALIBRATE_ZERO};

    return uart_bus_write(mhz19.uart_port, uart_tx, sizeof(uart_tx));
}

esp_err_t mhz19_calibrate_span(uint16_t span){
    if (!mhz19.initialized) return ESP_FAIL;

    uint8_t uart_tx[9] = {STARTING_BYTE,
                      SENSOR_NUM,
                      CMD_CALIBRATE_SPAN,
                      (span >> 8) & 0xFF,
                      (span & 0xFF),
                      0x00,
                      0x00,
                      0x00,
                      0x00};

    uart_tx[8] = mhz19_checksum(uart_tx);

    return uart_bus_write(mhz19.uart_port, uart_tx, sizeof(uart_tx));
}
