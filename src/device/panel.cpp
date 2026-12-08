#include <Arduino.h>
#include <SPI.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include "display/render.h"
#include "panel.h"

namespace {
constexpr int cs = 15, dc = 16, reset = 17, busy = 18, enable = 47;
extern const uint8_t art[] asm("_binary_src_display_assets_face_bin_start");
FrameBuffer frame;

void reg(uint8_t cmd, std::initializer_list<uint8_t> bytes = {}) {
    digitalWrite(dc, LOW);
    digitalWrite(cs, LOW);
    SPI.transfer(cmd);
    digitalWrite(dc, HIGH);
    for (auto b : bytes) SPI.transfer(b);
    digitalWrite(cs, HIGH);
}

bool idle() {
    delay(8);
    if (!digitalRead(busy)) return true;
    auto start=millis();
    auto pin=gpio_num_t(busy);
    bool armed=gpio_wakeup_enable(pin,GPIO_INTR_LOW_LEVEL)==ESP_OK &&
               esp_sleep_enable_gpio_wakeup()==ESP_OK;
    while (digitalRead(busy)) {
        auto elapsed=millis()-start;
        if (elapsed>=8000) break;
        if (armed && esp_sleep_enable_timer_wakeup((8000-elapsed)*1000ULL)==ESP_OK) {
            if (esp_light_sleep_start()==ESP_OK) continue;
        }
        delay(3);
    }
    gpio_wakeup_disable(pin);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
    return !digitalRead(busy);
}

void plane(uint8_t cmd, Face f) {
    renderFace(f,art,frame);
    reg(0x4e, {0x1f,3});
    reg(0x4f, {0,0});
    reg(cmd);
    digitalWrite(cs, LOW);
    SPI.writeBytes(&frame[0][0], sizeof(frame));
    digitalWrite(cs, HIGH);
}

bool update(Face previous, Face current, bool full) {
    if (!idle()) return false;
    reg(0x12);
    if (!idle()) return false;
    reg(0x18, {0x80});
    reg(0x3c, {uint8_t(full ? 1 : 0x80)});
    reg(0x0c, {0xae,0xc7,0xc3,0xc0,0x80});
    reg(1, {0xdf,1,2});
    reg(0x11, {2});
    reg(0x44, {0x1f,3,0,0});
    reg(0x45, {0,0,0xdf,1});
    plane(0x26, full ? current : previous);
    plane(0x24, current);
    reg(0x21, {0,0});
    reg(0x22, {uint8_t(full ? 0xf7 : 0xff)});
    reg(0x20);
    if (!idle()) return false;
    reg(0x10, {3});
    delay(5);
    return true;
}
}

bool refresh(Face previous, Face current, bool full) {
    for (int p : {cs,dc,reset,enable,8}) pinMode(p, OUTPUT);
    digitalWrite(8,HIGH);
    digitalWrite(cs,HIGH);
    digitalWrite(enable,HIGH);
    delay(15);
    pinMode(busy,INPUT);
    digitalWrite(reset,LOW);
    delay(10);
    digitalWrite(reset,HIGH);
    SPI.begin(13,-1,14,cs);
    SPI.beginTransaction(SPISettings(10000000,MSBFIRST,SPI_MODE0));
    bool ok = update(previous,current,full);
    SPI.endTransaction();
    SPI.end();
    digitalWrite(enable,LOW);
    return ok;
}
