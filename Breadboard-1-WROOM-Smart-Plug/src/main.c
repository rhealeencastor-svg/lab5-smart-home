#include "../../Lab5RainMaker.h"
#include "driver/gpio.h"
#include "freertos/semphr.h"
#include "plug.h"

#define RELAY GPIO_NUM_25
#define LED GPIO_NUM_26
#define BUTTON GPIO_NUM_27
#define ACTIVE_LOW false

static SemaphoreHandle_t lock;
static esp_rmaker_param_t *power;
static bool on;

static void set_outputs(bool state)
{
    ESP_ERROR_CHECK(gpio_set_level(RELAY, relay_level(state, ACTIVE_LOW)));
    ESP_ERROR_CHECK(gpio_set_level(LED, state));
    on = state;
    ESP_LOGI("BB1", "Relay and LED %s", on ? "ON" : "OFF");
}

static esp_err_t write_cb(const esp_rmaker_device_t *dev, const esp_rmaker_param_t *param,
                          esp_rmaker_param_val_t value, void *data, esp_rmaker_write_ctx_t *ctx)
{
    if (param != power) return ESP_OK;
    xSemaphoreTake(lock, portMAX_DELAY);
    set_outputs(value.val.b);
    esp_err_t result = esp_rmaker_param_update(param, value);
    xSemaphoreGive(lock);
    return result;
}

void app_main(void)
{
    lock = xSemaphoreCreateMutex();
    if (!lock) abort();
    set_outputs(false);
    gpio_config_t outputs = {.pin_bit_mask = (1ULL << RELAY) | (1ULL << LED), .mode = GPIO_MODE_OUTPUT};
    gpio_config_t input = {.pin_bit_mask = 1ULL << BUTTON, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    ESP_ERROR_CHECK(gpio_config(&outputs));
    ESP_ERROR_CHECK(gpio_config(&input));
    esp_rmaker_node_t *node = lab_init("Lab 5 BB1", "Plug");
    esp_rmaker_device_t *plug = esp_rmaker_device_create("Lab 5 Plug", ESP_RMAKER_DEVICE_PLUG, NULL);
    ESP_ERROR_CHECK(esp_rmaker_device_add_cb(plug, write_cb, NULL));
    ESP_ERROR_CHECK(esp_rmaker_device_add_param(plug, esp_rmaker_name_param_create(ESP_RMAKER_DEF_NAME_PARAM, "Lab 5 Plug")));
    power = esp_rmaker_power_param_create(ESP_RMAKER_DEF_POWER_NAME, false);
    ESP_ERROR_CHECK(esp_rmaker_device_add_param(plug, power));
    ESP_ERROR_CHECK(esp_rmaker_device_assign_primary_param(plug, power));
    lab_start(node, plug);

    button_t button = {.pressed = gpio_get_level(BUTTON) == 0};
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(10));
        if (!button_press(&button, gpio_get_level(BUTTON) == 0)) continue;
        xSemaphoreTake(lock, portMAX_DELAY);
        set_outputs(!on);
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_rmaker_param_update_and_report(power, esp_rmaker_bool(on)));
        xSemaphoreGive(lock);
    }
}
