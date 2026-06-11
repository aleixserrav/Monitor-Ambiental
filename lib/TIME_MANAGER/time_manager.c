#define LOG_LOCAL_LEVEL ESP_LOG_INFO
#include "time_manager.h"


static const char* TAG = "TIME_MANAGER";
static volatile bool time_synchronized = false;
static bool initialized = false;

/* Marks the time manager as synchronized after an SNTP update. */
static void time_sync_callback(struct timeval*){
    time_synchronized = true;
}


esp_err_t time_manager_init(const time_manager_config_t* config){
    if (config == NULL){
        return ESP_ERR_INVALID_ARG;
    }

    if (initialized){
        return ESP_OK;
    }

    setenv("TZ", config->timezone, 1);
    tzset();

    esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, config->ntp_server);
    esp_sntp_set_sync_interval(config->sync_interval_ms);
    esp_sntp_set_sync_mode(config->sync_mode);
    esp_sntp_set_time_sync_notification_cb(time_sync_callback);
    esp_sntp_init();
    initialized = true;

    return ESP_OK;
}

/* Formats the current local time as an ISO 8601-like string. */
esp_err_t time_manager_get_datetime(char *buffer, size_t len){
    if (buffer == NULL || len == 0){
        return ESP_ERR_INVALID_ARG;
    }

    if (!time_synchronized){
        ESP_LOGW(TAG, "Synchronization not completed"); 
        return ESP_ERR_INVALID_STATE;
    }

    time_t now;
    struct tm timeinfo;

    time(&now);
    localtime_r(&now, &timeinfo);

    if (strftime(buffer, len, "%Y-%m-%dT%H:%M:%S%z", &timeinfo) == 0){
        return ESP_FAIL;
    }

    return ESP_OK;
}

int64_t time_manager_get_datetime_us(void){
    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    return (int64_t)tv_now.tv_sec * 1000000L + (int64_t)tv_now.tv_usec;
}

esp_err_t time_manager_restart_sync(void){
    if (!esp_sntp_enabled()) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_sntp_set_sync_status(SNTP_SYNC_STATUS_RESET);

    if (!esp_sntp_restart()) {
        return ESP_FAIL;
    }

    return ESP_OK;
}

esp_err_t time_manager_set_timezone(const char *timezone){
    if (timezone == NULL){
        return ESP_ERR_INVALID_ARG;
    }

    if (setenv("TZ", timezone, 1) != 0){
        return ESP_FAIL;
    }

    tzset();

    return ESP_OK;
}

esp_err_t time_manager_set_ntp_server(const char *server){
    if (server == NULL){
        return ESP_ERR_INVALID_ARG;
    }

    esp_sntp_setservername(0, server);
    return ESP_OK;
}

esp_err_t time_manager_set_sync_interval(uint32_t interval_ms){
    if (interval_ms == 0){
        return ESP_ERR_INVALID_ARG;
    }

    esp_sntp_set_sync_interval(interval_ms);
    return ESP_OK;
}

esp_err_t time_manager_set_sync_mode(sntp_sync_mode_t mode){
    if (mode != SNTP_SYNC_MODE_IMMED && mode != SNTP_SYNC_MODE_SMOOTH){
        return ESP_ERR_INVALID_ARG;
    }

    esp_sntp_set_sync_mode(mode);
    return ESP_OK;
}

bool time_manager_is_synchronized(void){
    return time_synchronized;
}
