#include "screen.h"
#include <string.h>

#define OLED_HEIGHT         64
#define OLED_WIDTH          128
#define OLED_DISPLAY_SIZE   (OLED_HEIGHT * OLED_WIDTH / 8U)
#define OLED_FONT_SCALE     2

typedef struct {
    i2c_port_t i2c_port;
    uint8_t i2c_addr;
    uint8_t oled_display[OLED_DISPLAY_SIZE];
} screen_t;

static screen_t screen;
static bool initialized = false;

static const uint8_t font5x7[][5] = {

  // SPACE ' '
  {0x00, 0x00, 0x00, 0x00, 0x00},

  // '.'
  {0x00, 0x60, 0x60, 0x00, 0x00},

  // '0'
  {0x3E, 0x51, 0x49, 0x45, 0x3E},

  // '1'
  {0x00, 0x42, 0x7F, 0x40, 0x00},

  // '2'
  {0x42, 0x61, 0x51, 0x49, 0x46},

  // '3'
  {0x21, 0x41, 0x45, 0x4B, 0x31},

  // '4'
  {0x18, 0x14, 0x12, 0x7F, 0x10},

  // '5'
  {0x27, 0x45, 0x45, 0x45, 0x39},

  // '6'
  {0x3C, 0x4A, 0x49, 0x49, 0x30},

  // '7'
  {0x01, 0x71, 0x09, 0x05, 0x03},

  // '8'
  {0x36, 0x49, 0x49, 0x49, 0x36},

  // '9'
  {0x06, 0x49, 0x49, 0x29, 0x1E},

  // ':'
  {0x00, 0x36, 0x36, 0x00, 0x00},

  // 'A'
  {0x7E, 0x11, 0x11, 0x11, 0x7E},

  // 'C'
  {0x3E, 0x41, 0x41, 0x41, 0x22},

  // 'E'
  {0x7F, 0x49, 0x49, 0x49, 0x41},

  // 'M'
  {0x7F, 0x02, 0x04, 0x02, 0x7F},

  // 'P'
  {0x7F, 0x09, 0x09, 0x09, 0x06},

  // 'R'
  {0x7F, 0x09, 0x19, 0x29, 0x46},

  // 'T'
  {0x01, 0x01, 0x7F, 0x01, 0x01},

  // 'O'
  {0x3E, 0x41, 0x41, 0x41, 0x3E},

  // 'H'
  {0x7F, 0x08, 0x08, 0x08, 0x7F},

  // 'U'
  {0x3F, 0x40, 0x40, 0x40, 0x3F},

  // '%'
  {0x23, 0x13, 0x08, 0x64, 0x62},
};

/* Maps supported ASCII characters to their position in the local font table. */
static int font_get_index(char c){
  switch (c) {
    case ' ': return 0;
    case '.': return 1;
    case '0': return 2;
    case '1': return 3;
    case '2': return 4;
    case '3': return 5;
    case '4': return 6;
    case '5': return 7;
    case '6': return 8;
    case '7': return 9;
    case '8': return 10;
    case '9': return 11;
    case ':': return 12;
    case 'A': return 13;
    case 'C': return 14;
    case 'E': return 15;
    case 'M': return 16;
    case 'P': return 17;
    case 'R': return 18;
    case 'T': return 19;
    case 'O': return 20;
    case 'H': return 21;
    case 'U': return 22;
    case '%': return 23;

    default : return 0;
  }
}

/* Sets or clears one pixel in the local OLED framebuffer. */
static void oled_draw_pixel(uint8_t x, uint8_t y, bool on){
  if (x >= OLED_WIDTH || y >= OLED_HEIGHT) {
    return;
  }

  uint16_t index = x + (y / 8) * OLED_WIDTH;
  uint8_t bit = y % 8;

  if (on) {
    screen.oled_display[index] |= (1 << bit);
  } else {
    screen.oled_display[index] &= ~(1 << bit);
  }
}

/* Draws one scaled character into the local OLED framebuffer. */
static void oled_draw_char(char c, uint8_t x, uint8_t y){
    if (c == '\0') return;

    const int idx = font_get_index(c);
    const uint8_t* column_pattern = font5x7[idx];

    for (uint8_t col = 0; col < 5; col++){
        uint8_t bits = column_pattern[col];

        for (uint8_t row = 0; row < 7; row++){
            bool on = (bits >> row) & 0x01;
            for (uint8_t sx = 0; sx < OLED_FONT_SCALE; sx++){
                for (uint8_t sy = 0; sy < OLED_FONT_SCALE; sy++){
                    oled_draw_pixel(
                        x + col * OLED_FONT_SCALE + sx,
                        y + row * OLED_FONT_SCALE + sy,
                        on
                    );
                }
            }
        }
    }
}

/* Sends one or more SSD1306 command bytes through I2C. */
static esp_err_t screen_send_command(uint8_t* cmd, size_t len){
    if (cmd == NULL || len == 0){
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx_buffer[64];

    if (len + 1 > sizeof(tx_buffer)) {
        return ESP_ERR_INVALID_SIZE;
    }

    tx_buffer[0] = 0x00;
    memcpy(tx_buffer + 1, cmd, len);

    return i2c_master_write_slave(screen.i2c_port, screen.i2c_addr, tx_buffer, len + 1, 1000);
}

esp_err_t screen_init(i2c_port_t port, uint8_t address){
    if (initialized){
        return ESP_OK;
    }
    
    screen.i2c_port = port;
    screen.i2c_addr = address;
    vTaskDelay(pdMS_TO_TICKS(100));

    uint8_t cmds[] = {
        0xAE,        // Display OFF

        0xD5, 0x80,  // Display clock divide ratio / oscillator frequency
        0xA8, 0x3F,  // Multiplex ratio: 64 lines
        0xD3, 0x00,  // Display offset = 0
        0x40,        // Display start line = 0

        0x8D, 0x14,  // Charge pump enable

        0x20, 0x00,  // Horizontal addressing mode

        0xA1,        // Segment remap
        0xC8,        // COM output scan direction remapped

        0xDA, 0x12,  // COM pins config for 128x64

        0x81, 0x7F,  // Contrast
        0xD9, 0xF1,  // Pre-charge period
        0xDB, 0x40,  // VCOMH deselect level

        0xA4,        // Resume RAM content display
        0xA6,        // Normal display
        0x2E,        // Deactivate scroll

        0xAF         // Display ON
    };

    esp_err_t err = screen_send_command(cmds, sizeof(cmds));
    if (err != ESP_OK) return err;
    initialized = true;

    return screen_clear();
}

esp_err_t screen_clear(void){
    if (!initialized){
        return ESP_FAIL;
    }

    memset(screen.oled_display, 0x00, sizeof(screen.oled_display));

    uint8_t cmds[] = {
        0x20, 0x00,         // Horizontal addressing mode.
        0x21, 0x00, 0x7F,   // Full column range: 0 to 127.
        0x22, 0x00, 0x07,   // Full page range: 0 to 7.
    };

    esp_err_t err = screen_send_command(cmds, sizeof(cmds));
    if (err != ESP_OK) return err;

    uint8_t tx_buffer[OLED_DISPLAY_SIZE + 1];
    tx_buffer[0] = 0x40;
    memcpy(tx_buffer + 1, screen.oled_display, sizeof(screen.oled_display));

    return i2c_master_write_slave(screen.i2c_port, screen.i2c_addr, tx_buffer, sizeof(tx_buffer), 1000);
}

esp_err_t screen_draw_text(uint8_t x, uint8_t y, const char* text, size_t len){
    if (text == NULL || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!initialized){
        return ESP_FAIL;
    }

    const uint8_t char_width = 5 * OLED_FONT_SCALE;
    const uint8_t char_height = 7 * OLED_FONT_SCALE;

    if (y > (OLED_HEIGHT - char_height)){
        return ESP_ERR_INVALID_ARG;
    }

    for (size_t i = 0; i < len; i++) {
        if (x > (OLED_WIDTH - char_width)) {
            break;
        }

        oled_draw_char(text[i], x, y);
        x += char_width + 1;
    }

    uint8_t cmds[] = {
        0x20, 0x00,
        0x21, 0x00, 0x7F,
        0x22, 0x00, 0x07
    };

    esp_err_t err = screen_send_command(cmds, sizeof(cmds));
    if (err != ESP_OK) {
        return err;
    }

    static uint8_t tx_buffer[OLED_DISPLAY_SIZE + 1];

    tx_buffer[0] = 0x40;
    memcpy(tx_buffer + 1, screen.oled_display, OLED_DISPLAY_SIZE);

    return i2c_master_write_slave(screen.i2c_port, screen.i2c_addr, tx_buffer, sizeof(tx_buffer), 1000);
}



