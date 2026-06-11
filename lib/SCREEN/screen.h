#pragma once

#include "i2c_bus.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the OLED screen connected through I2C.
 *
 * Sends the SSD1306 initialization sequence and clears the internal framebuffer.
 *
 * @param port I2C port used by the display.
 * @param address I2C address of the display.
 * @return ESP_OK if the screen is ready, or an ESP-IDF/I2C error.
 */
esp_err_t screen_init(i2c_port_t port, uint8_t address);

/**
 * @brief Draws text into the internal framebuffer and updates the screen.
 *
 * The current font supports only the characters defined in the local font
 * table. Unsupported characters are drawn as spaces.
 *
 * @param x Horizontal pixel position.
 * @param y Vertical pixel position.
 * @param text Text buffer to draw.
 * @param len Number of characters to process from text.
 * @return ESP_OK if the screen is updated, or an ESP-IDF/I2C error.
 */
esp_err_t screen_draw_text(uint8_t x, uint8_t y, const char* text, size_t len);

/**
 * @brief Clears the framebuffer and the OLED screen.
 *
 * @return ESP_OK if the clear operation is sent correctly, or an I2C error.
 */
esp_err_t screen_clear(void);

#ifdef __cplusplus
}
#endif
