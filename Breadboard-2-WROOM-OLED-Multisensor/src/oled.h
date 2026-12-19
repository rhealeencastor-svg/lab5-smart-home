#pragma once
#include <string.h>
#include "driver/i2c_master.h"
#include "esp_log.h"

// 5 columns per character, least significant bit is the top pixel.
static const char letters[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.-%";
static const uint8_t glyphs[][5] = {
 {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
 {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
 {54,73,73,73,54},{6,73,73,41,30},
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
 {3,4,120,4,3},{97,81,73,69,67},{0,96,96,0,0},{8,8,8,8,8},{35,19,8,100,98}
};
static i2c_master_dev_handle_t oled;
static void line(int page, const char *text)
{
    if (!oled) return;
    uint8_t pos[] = {0, 0xb0 | page, 0, 0x10};
    uint8_t data[129] = {0x40};
    for (int i=0; i<21 && text[i]; ++i) {
        const char *p = strchr(letters, text[i]);
        if (p) memcpy(data+1+i*6, glyphs[p-letters], 5);
    }
    if (i2c_master_transmit(oled,pos,sizeof pos,100) != ESP_OK ||
        i2c_master_transmit(oled,data,sizeof data,100) != ESP_OK) {
        // Keep the handle so the next sample can refresh the page.
        ESP_LOGW("BB2", "OLED write failed on page %d", page);
    }
}

static void oled_init(void)
{
    const uint8_t init[] = {0,0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,
        0x20,2,0xa1,0xc8,0xda,0x12,0x81,0x7f,0xd9,0xf1,0xdb,0x40,0xa4,0xa6,0xaf};
    if (oled && i2c_master_transmit(oled,init,sizeof init,100)!=ESP_OK) oled=NULL;
    for (int i=0;i<8;i++) line(i, i==0 ? "LAB 5 MULTISENSOR" : "");
}
