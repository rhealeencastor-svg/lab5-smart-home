#include "../../Lab5RainMaker.h"
#include "bme280_sensor.h"
#include "oled.h"
#include "light.h"
#include "esp_rmaker_mqtt.h"
#include "esp_wifi.h"
#include "esp_timer.h"

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t tsl;
static esp_rmaker_param_t *temp, *humidity, *light;

static i2c_master_dev_handle_t attach(uint8_t addr)
{
    if (i2c_master_probe(bus, addr, 100) != ESP_OK) return NULL;
    i2c_device_config_t cfg = {.device_address=addr, .dev_addr_length=I2C_ADDR_BIT_LEN_7, .scl_speed_hz=100000};
    i2c_master_dev_handle_t dev;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &cfg, &dev));
    return dev;
}

static bool write_reg(uint8_t reg, uint8_t value)
{
    uint8_t bytes[] = {reg, value};
    return i2c_master_transmit(tsl, bytes, 2, 100) == ESP_OK;
}

static int channel(uint8_t reg)
{
    uint8_t d[2];
    if (i2c_master_transmit_receive(tsl, &reg, 1, d, 2, 100) != ESP_OK) return -1;
    return d[0] | (d[1] << 8);
}

// Wait for a fresh conversion after switching gain.
static int read_lux(void)
{
    static bool high;
    if (!tsl) return LIGHT_MISSING;
    int a = channel(0xac);
    if (a < 0) return LIGHT_MISSING;
    if ((!high && a < 500) || (high && a > 60000)) {
        if (!write_reg(0x81, high ? 2 : 0x12)) return LIGHT_MISSING;
        high = !high;
        vTaskDelay(pdMS_TO_TICKS(450));
        a = channel(0xac);
    }
    return light_lux(a, channel(0xae), high);
}

static void sensors_init(void)
{
    i2c_master_bus_config_t cfg = {.i2c_port=I2C_NUM_0, .sda_io_num=GPIO_NUM_23,
        .scl_io_num=GPIO_NUM_22, .clk_source=I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt=7, .flags.enable_internal_pullup=true};
    ESP_ERROR_CHECK(i2c_new_master_bus(&cfg,&bus));
    // Report addresses even for modules we do not recognize.
    for (int addr=0x08; addr<=0x77; ++addr) {
        if (i2c_master_probe(bus, addr, 50) == ESP_OK)
            ESP_LOGI("BB2","I2C detected 0x%02X",addr);
    }
    bool bme = bme280_sensor_init(bus) == ESP_OK;
    // ADDR floating, grounded, or tied to 3.3 V.
    const uint8_t addresses[] = {0x39,0x29,0x49};
    for (size_t i=0; i<sizeof addresses; ++i) {
        tsl = attach(addresses[i]);
        if (!tsl) continue;
        uint8_t reg=0x8a, id;
        if (i2c_master_transmit_receive(tsl,&reg,1,&id,1,100)==ESP_OK &&
            ((id >> 4)==5 || (id >> 4)==1)) break;
        i2c_master_bus_rm_device(tsl);
        tsl=NULL;
    }
    if (tsl && (!write_reg(0x80,3) || !write_reg(0x81,2))) tsl=NULL;
    oled = attach(0x3c);
    if (!oled) oled = attach(0x3d);
    oled_init();
    ESP_LOGI("BB2","BME280 %s | TSL2561 %s | SSD1306 %s", bme?"OK":"missing",
             tsl?"OK":"missing", oled?"OK":"missing");
    vTaskDelay(pdMS_TO_TICKS(450));
}

static void sample(void)
{
    static int64_t next;
    environment_reading_t env;
    bool valid = bme280_sensor_read(&env) == ESP_OK;
    int lux = read_lux();
    int level = light_percent(lux);
    char t[32]="TEMP --", h[32]="HUMIDITY --", l[32]="LIGHT --", pct[32]="LEVEL --";
    if (valid) {
        snprintf(t,sizeof t,"TEMP %.1f C",env.temperature_c);
        snprintf(h,sizeof h,"HUMIDITY %.1f%%",env.humidity_pct);
    }
    if (lux == LIGHT_OVER_RANGE) {
        snprintf(l,sizeof l,"LIGHT OVER RANGE");
    } else if (level >= 0) {
        snprintf(l,sizeof l,"LIGHT %d LUX",lux);
        snprintf(pct,sizeof pct,"LEVEL %d%%",level);
    }
    wifi_ap_record_t ap;
    bool wifi = esp_wifi_sta_get_ap_info(&ap)==ESP_OK;
    bool online = wifi && esp_rmaker_is_mqtt_connected();
    const char *cloud = online ? "RAINMAKER ONLINE" : "RAINMAKER OFFLINE";
    line(2,t); line(3,h); line(4,l); line(5,pct);
    line(6,cloud);
    line(7,wifi ? "WIFI CONNECTED" : "WIFI OFFLINE");
    ESP_LOGI("BB2","%s | %s | %s | %s | %s",t,h,l,pct,cloud);
    int64_t now = esp_timer_get_time();
    if (online && now >= next) {
        next = now + 15000000;
        if (valid) {
            ESP_ERROR_CHECK_WITHOUT_ABORT(esp_rmaker_param_update_and_report(temp,esp_rmaker_float(env.temperature_c)));
            ESP_ERROR_CHECK_WITHOUT_ABORT(esp_rmaker_param_update_and_report(humidity,esp_rmaker_float(env.humidity_pct)));
        }
        if (level >= 0) {
            ESP_ERROR_CHECK_WITHOUT_ABORT(esp_rmaker_param_update_and_report(light,esp_rmaker_int(level)));
        }
    }
}

void app_main(void)
{
    sensors_init();
    esp_rmaker_node_t *node = lab_init("Lab 5 BB2","Sensor");
    const char *name = "Lab 5 Multisensor";
    esp_rmaker_device_t *dev = esp_rmaker_device_create(name,"esp.device.sensor",NULL);
    ESP_ERROR_CHECK(esp_rmaker_device_add_param(dev,esp_rmaker_name_param_create(ESP_RMAKER_DEF_NAME_PARAM,name)));
    light = esp_rmaker_param_create("Light intensity", ESP_RMAKER_PARAM_INTENSITY,esp_rmaker_int(0),PROP_FLAG_READ);
    ESP_ERROR_CHECK(esp_rmaker_param_add_bounds(light, esp_rmaker_int(0), esp_rmaker_int(100), esp_rmaker_int(1)));
    temp = esp_rmaker_temperature_param_create("Temperature",0);
    humidity = esp_rmaker_param_create("Humidity","esp.param.humidity",esp_rmaker_float(0),PROP_FLAG_READ);
    ESP_ERROR_CHECK(esp_rmaker_device_add_param(dev,light));
    ESP_ERROR_CHECK(esp_rmaker_device_add_param(dev,temp));
    ESP_ERROR_CHECK(esp_rmaker_device_add_param(dev,humidity));
    ESP_ERROR_CHECK(esp_rmaker_device_assign_primary_param(dev,light));
    lab_start(node,dev);
    for (;;) {
        sample();
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
