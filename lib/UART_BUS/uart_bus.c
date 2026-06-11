#include "uart_bus.h"

esp_err_t uart_bus_init(uart_port_t port,
                        int tx_pin,
                        int rx_pin,
                        int baud_rate,
                        int rx_buffer_size,
                        int tx_buffer_size){

    uart_config_t uart_config = {};
    uart_config.baud_rate = baud_rate;
    uart_config.data_bits = UART_DATA_8_BITS;
    uart_config.parity = UART_PARITY_DISABLE;
    uart_config.stop_bits = UART_STOP_BITS_1;
    uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    uart_config.source_clk = UART_SCLK_APB;

    esp_err_t err;

    err = uart_param_config(port, &uart_config);
    if (err != ESP_OK) return err;

    err = uart_set_pin(port, tx_pin, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (err != ESP_OK) return err;

    err = uart_driver_install(port, rx_buffer_size, tx_buffer_size, 0, NULL, 0);
    if (err != ESP_OK) return err;

    return uart_flush_input(port);
}

esp_err_t uart_bus_write(uart_port_t port,
                         const uint8_t* data,
                         size_t len){

    if (data == NULL || len == 0) return ESP_ERR_INVALID_ARG;

    int bytes = uart_write_bytes(port, data, len);

    if (bytes < 0 || bytes != (int)len) {
        return ESP_FAIL;
    }

    if (bytes == 0) {
        return ESP_ERR_TIMEOUT;
    }

    return ESP_OK;
}

esp_err_t uart_bus_read(uart_port_t port,
                        uint8_t* data,
                        size_t len,
                        uint32_t timeout_ms){

    if (data == NULL || len == 0 || timeout_ms == 0) return ESP_ERR_INVALID_ARG;

    int bytes = uart_read_bytes(port, data, len, pdMS_TO_TICKS(timeout_ms));

    if (bytes < 0 || bytes != len) {
        return ESP_FAIL;
    }

    if (bytes == 0) {
        return ESP_ERR_TIMEOUT;
    }

    return ESP_OK;
}