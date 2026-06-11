#include "mqtt_manager.h"
#include "mqtt_client.h"
#include "esp_log.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include <stdio.h>
#include <string.h>

#define MQTT_CONNECTED_BIT  BIT0


static const char* TAG = "MQTT_MANAGER";
static const char* TOPIC_CMD = "home/office/cmd";
static const char* TOPIC_STATE = "home/office/state";

static QueueHandle_t queue;
static esp_mqtt_client_handle_t client;
static bool initialized = false;
static EventGroupHandle_t mqtt_event_group = NULL;

/* Returns the connection state stored in the MQTT event group. */
bool mqtt_is_connected(void){
  if (mqtt_event_group == NULL){
    return false;
  }

  EventBits_t bits = xEventGroupGetBits(mqtt_event_group);

  if ((bits & MQTT_CONNECTED_BIT) != 0){
    return true;
  } else {
    return false;
  }
}

/* Updates connection state and copies received command payloads into the queue. */
static void mqtt_event_handler(void* handler_args, esp_event_base_t base, int32_t event_id, void* event_data){
  esp_mqtt_event_handle_t event =  static_cast<esp_mqtt_event_handle_t>(event_data);
  
  switch((esp_mqtt_event_id_t)event_id){
    case MQTT_EVENT_CONNECTED:
      xEventGroupSetBits(mqtt_event_group, MQTT_CONNECTED_BIT);
      esp_mqtt_client_subscribe(client, TOPIC_CMD, 0);
      ESP_LOGI(TAG, "Connected and subscribed!");
      break;

    case MQTT_EVENT_DISCONNECTED:
      xEventGroupClearBits(mqtt_event_group, MQTT_CONNECTED_BIT);
      ESP_LOGI(TAG, "Disconnected");
      break;

    case MQTT_EVENT_DATA: {
      mqtt_message_t message;

      if (event->topic_len >= sizeof(message.topic) ||
          event->data_len >= sizeof(message.payload)){
            ESP_LOGW(TAG, "MQTT message too large");
            return;
      }

      memcpy(message.topic, event->topic, event->topic_len);
      message.topic[event->topic_len] = '\0';      

      memcpy(message.payload, event->data, event->data_len);
      message.payload[event->data_len] = '\0';
      message.len = event->data_len;

      ESP_LOGI(TAG, "MQTT message received!\n - topic = %s\n - payload = %s\n", message.topic, message.payload);
      
      if (xQueueSend(queue, &message, 0) != pdTRUE){
        ESP_LOGW(TAG, "Error sending queue");
      }

      break;
    }

    case MQTT_EVENT_ERROR:
      ESP_LOGE(TAG, "MQTT error");
      break;

    default:
      break;
  }
}

esp_err_t mqtt_init(const mqtt_manager_config_t* config){
    if (config == NULL || config->host == NULL || config->client_id == NULL){
      ESP_LOGE(TAG, "Invalid MQTT configuration");
      return ESP_ERR_INVALID_ARG;
    }

    if (initialized){
      return ESP_OK;
    }
    
    mqtt_event_group = xEventGroupCreate();
    if (mqtt_event_group == NULL){
      ESP_LOGE(TAG, "Error creating MQTT event group");
      return ESP_ERR_NO_MEM;
    }

    queue = xQueueCreate(5, sizeof(mqtt_message_t));
    if (queue == NULL){
      ESP_LOGW(TAG, "Error creating MQTT queue");
      vEventGroupDelete(mqtt_event_group);
      mqtt_event_group = NULL;
      return ESP_ERR_NO_MEM;
    }

    /* Build the broker URI from the application-provided configuration. */
    char uri[128] = {0};
    int written = snprintf(uri, sizeof(uri), "mqtt://%s:%d", config->host, config->port);
    if ((written < 0) || ((size_t)written >= sizeof(uri))) {
      ESP_LOGE(TAG, "MQTT broker URI too long");
      vQueueDelete(queue);
      queue = NULL;
      vEventGroupDelete(mqtt_event_group);
      mqtt_event_group = NULL;
      return ESP_ERR_INVALID_ARG;
    }

    esp_mqtt_client_config_t mqtt_config = {};
    mqtt_config.broker.address.uri = uri;
    mqtt_config.credentials.client_id = config->client_id;
    mqtt_config.credentials.username = config->username;
    mqtt_config.credentials.authentication.password = config->password;
    mqtt_config.session.keepalive = config->keepalive;
    mqtt_config.buffer.size = config->buffer_size;

    client = esp_mqtt_client_init(&mqtt_config);
    if (client == NULL) {
      ESP_LOGE(TAG, "Error creating MQTT client");
      vQueueDelete(queue);
      queue = NULL;
      vEventGroupDelete(mqtt_event_group);
      mqtt_event_group = NULL;
      return ESP_FAIL;
    }

    esp_err_t err = esp_mqtt_client_register_event(client, MQTT_EVENT_ANY, mqtt_event_handler, NULL);
    if (err != ESP_OK) {
      ESP_LOGE(TAG, "Error registering MQTT event handler: %s", esp_err_to_name(err));
      esp_mqtt_client_destroy(client);
      client = NULL;
      vQueueDelete(queue);
      queue = NULL;
      vEventGroupDelete(mqtt_event_group);
      mqtt_event_group = NULL;
      return err;
    }

    err = esp_mqtt_client_start(client);
    if (err != ESP_OK) {
      ESP_LOGE(TAG, "Error starting MQTT client: %s", esp_err_to_name(err));
      esp_mqtt_client_destroy(client);
      client = NULL;
      vQueueDelete(queue);
      queue = NULL;
      vEventGroupDelete(mqtt_event_group);
      mqtt_event_group = NULL;
      return err;
    }

    initialized = true;

    return ESP_OK;
}


bool mqtt_message_received(mqtt_message_t* msg){
  if (msg == NULL || queue == NULL || !initialized) return false;

  return xQueueReceive(queue, msg, 0) == pdTRUE;
}


bool mqtt_publish(const char* payload, bool retain, uint8_t qos){
  if (payload == NULL || client == NULL || !initialized || !mqtt_is_connected()){
    return false;
  }

  int id = esp_mqtt_client_publish(client, TOPIC_STATE, payload, 0, qos, retain);
  if (id == -1){
    return false;
  }

  return true;
}
