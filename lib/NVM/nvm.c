#include "nvm.h"
#include "nvs_flash.h"

#define NVM_NAMESPACE "air_config"


esp_err_t nvm_init(void){
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND){
        esp_err_t ret = nvs_flash_erase();
        if (ret != ESP_OK){
            return ret;
        }

        err = nvs_flash_init();
    }
   
    if (err != ESP_OK){
        return err;
    }

    return ESP_OK;
}

esp_err_t nvm_write(const char *key, const void *data, size_t size){
    if (key == NULL || data == NULL || size == 0){
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t nvs_handle = 0;
    esp_err_t err = nvs_open(NVM_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK){
        return err;
    }

    err = nvs_set_blob(nvs_handle, key, data, size);
    if (err != ESP_OK){
        nvs_close(nvs_handle);
        return err;
    }

    err = nvs_commit(nvs_handle);
    if (err != ESP_OK){
        nvs_close(nvs_handle);
        return err;
    }

    nvs_close(nvs_handle);

    return ESP_OK;
}


esp_err_t nvm_read(const char *key, void *data, size_t size){
    if (key == NULL || data == NULL || size == 0){
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVM_NAMESPACE, NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        return err;
    }

    size_t required_size = size;
    err = nvs_get_blob(nvs_handle, key, data, &required_size);

    nvs_close(nvs_handle);

    if (err != ESP_OK){
        return err;
    }

    if (required_size != size){
        return ESP_ERR_NVS_INVALID_LENGTH;
    }

    return ESP_OK;
}