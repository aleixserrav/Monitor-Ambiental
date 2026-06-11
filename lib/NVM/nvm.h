#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the non-volatile storage subsystem.
 *
 * If the NVS partition is full or was created by a newer version, it is erased
 * and initialized again.
 *
 * @return ESP_OK if NVS is ready, or an ESP-IDF/NVS error.
 */
esp_err_t nvm_init(void);

/**
 * @brief Writes a binary block to non-volatile storage.
 *
 * The data is stored as an NVS blob using the internal project namespace and
 * the provided key.
 *
 * @param key NVS key used to identify the stored block.
 * @param data Pointer to the data to store.
 * @param size Size of the data block in bytes.
 * @return ESP_OK if the data is committed, or an ESP-IDF/NVS error.
 */
esp_err_t nvm_write(const char *key, const void *data, size_t size);

/**
 * @brief Reads a binary block from non-volatile storage.
 *
 * The function expects the stored blob to have exactly the requested size.
 *
 * @param key NVS key used to identify the stored block.
 * @param data Pointer where the read data is copied.
 * @param size Expected size of the stored block in bytes.
 * @return ESP_OK if the data is read, or an ESP-IDF/NVS error.
 */
esp_err_t nvm_read(const char *key, void *data, size_t size);

#ifdef __cplusplus
}
#endif
