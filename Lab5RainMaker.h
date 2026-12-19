#pragma once
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_random.h"
#include "nvs_flash.h"
#include "app_network.h"
#include "esp_rmaker_core.h"
#include "esp_rmaker_standard_types.h"
#include "esp_rmaker_standard_params.h"
#include "esp_rmaker_schedule.h"
#include "esp_rmaker_scenes.h"
#include "esp_rmaker_ota.h"

static esp_rmaker_node_t *lab_init(const char *name, const char *type)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    app_network_init();
    // Enabling the schedule service below also starts time sync.
    esp_rmaker_config_t cfg = {.enable_time_sync = false};
    esp_rmaker_node_t *node = esp_rmaker_node_init(&cfg, name, type);
    if (!node) abort();
    return node;
}

static void lab_start(esp_rmaker_node_t *node, esp_rmaker_device_t *device)
{
    ESP_ERROR_CHECK(esp_rmaker_node_add_device(node, device));
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_rmaker_ota_enable_default());
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_rmaker_timezone_service_enable());
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_rmaker_schedule_enable());
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_rmaker_scenes_enable());
    esp_rmaker_system_serv_config_t sys = {SYSTEM_SERV_FLAGS_ALL, 2, 2, 2};
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_rmaker_system_service_enable(&sys));

    nvs_handle_t nv;
    ESP_ERROR_CHECK(nvs_open("lab5", NVS_READWRITE, &nv));
    uint32_t key;
    esp_err_t err = nvs_get_u32(nv, "pop", &key);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        key = esp_random();
        ESP_ERROR_CHECK(nvs_set_u32(nv, "pop", key));
        ESP_ERROR_CHECK(nvs_commit(nv));
    } else ESP_ERROR_CHECK(err);
    nvs_close(nv);
    static char proof[9];
    snprintf(proof, sizeof proof, "%08lx", (unsigned long)key);
    ESP_ERROR_CHECK(app_network_set_custom_pop(proof));
    ESP_ERROR_CHECK(esp_rmaker_start());
    ESP_ERROR_CHECK(app_network_start(POP_TYPE_CUSTOM));
}
