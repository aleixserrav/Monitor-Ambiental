#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief MQTT connection parameters provided by the application.
 *
 * Keeping the broker address and credentials outside the MQTT module makes the
 * driver reusable and avoids hardcoding private installation data here.
 */
typedef struct {
    const char* host;       /**< MQTT broker hostname or IP address. */
    uint16_t port;          /**< MQTT broker TCP port. */
    const char* client_id;  /**< Client identifier used by the broker. */
    const char* username;   /**< MQTT username, or NULL if not required. */
    const char* password;   /**< MQTT password, or NULL if not required. */
    int keepalive;
    int buffer_size;
} mqtt_manager_config_t;

/**
 * @brief MQTT message copied from the internal receive queue.
 */
typedef struct {
    char topic[128];      /**< Null-terminated MQTT topic. */
    char payload[256];    /**< Null-terminated MQTT payload. */
    size_t len;           /**< Payload length in bytes, excluding terminator. */
} mqtt_message_t;

/**
 * @brief Initialize and start the MQTT client.
 *
 * The broker address, port and credentials are supplied by the application
 * through the configuration structure. The function also creates the internal
 * receive queue and starts the ESP-IDF MQTT client.
 *
 * @param config MQTT connection configuration.
 *
 * @return ESP_OK on success, ESP error code otherwise.
 */
esp_err_t mqtt_init(const mqtt_manager_config_t* config);

/**
 * @brief Read one MQTT message from the internal queue.
 *
 * This function is non-blocking.
 *
 * @param msg  Destination structure where the message will be copied.
 *
 * @return true if a message was received, false otherwise.
 */
bool mqtt_message_received(mqtt_message_t *msg);

/**
 * @brief Publish a payload to the MQTT state topic.
 *
 * @param payload  Null-terminated payload to publish.
 * @param retain   true if the message published is retained, false otherwise.
 * @param qos      quality of service of the transfer.
 *
 * @return true if the MQTT client accepts the publish request, false otherwise.
 */
bool mqtt_publish(const char *payload, bool retain, uint8_t qos);

/**
 * @brief Check whether the MQTT client is currently connected.
 *
 * @return true if connected, false otherwise.
 */
bool mqtt_is_connected(void);

#ifdef __cplusplus
}
#endif
