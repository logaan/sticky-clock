#include "board.h"
#include <Arduino.h>
#include <Wire.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <sys/time.h>

namespace {
constexpr int ai=4, up=5, down=6, usb=9;
constexpr int keys[]={ai,up,down};
constexpr uint64_t mask(int pin) { return 1ULL<<pin; }
constexpr uint64_t allKeys=mask(ai)|mask(up)|mask(down);
constexpr int outputs[]={45,46,10,39,41,42,47,48};

void board() {
    for (auto p: outputs) {
        auto pin=gpio_num_t(p);
        gpio_set_level(pin,p==45 || p==46);
        gpio_set_direction(pin,GPIO_MODE_OUTPUT);
        gpio_hold_dis(pin);
        gpio_sleep_sel_dis(pin);
    }
    gpio_deep_sleep_hold_dis();
    for (int p: {ai,up,down}) {
        rtc_gpio_deinit(gpio_num_t(p));
        pinMode(p,INPUT_PULLUP);
    }
}


Key wakeKey() {
    auto pins=esp_sleep_get_ext1_wakeup_status();
    if (pins&mask(ai)) return Key::select;
    if (pins&mask(up)) return Key::up;
    if (pins&mask(down)) return Key::down;
    return Key::none;
}

uint64_t heldKeys() {
    uint64_t held=0;
    for (auto pin:keys) if (!digitalRead(pin)) held|=mask(pin);
    return held;
}

uint64_t releasedKeys(bool timerWake) {
    if (timerWake && !heldKeys()) return allKeys;
    auto start=millis(), lastPress=start;
    while (millis()-start<500 && millis()-lastPress<25) {
        if (heldKeys()) lastPress=millis();
        delay(2);
    }
    return allKeys & ~heldKeys();
}

void armButtons(uint64_t released) {
    for (auto p:keys) {
        auto pin=gpio_num_t(p);
        rtc_gpio_init(pin);
        rtc_gpio_set_direction(pin,RTC_GPIO_MODE_INPUT_ONLY);
        rtc_gpio_pullup_en(pin);
        rtc_gpio_pulldown_dis(pin);
    }
    if (released) ESP_ERROR_CHECK(esp_sleep_enable_ext1_wakeup(released,ESP_EXT1_WAKEUP_ANY_LOW));
}

void armMinuteTimer() {
    timeval tv;
    gettimeofday(&tv,nullptr);
    ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup((60-tv.tv_sec%60)*1000000LL-tv.tv_usec));
}
}

Wake startBoard() {
    board();
    Serial.begin(115200);
    Wire.begin(1,0,100000);
    pinMode(usb,INPUT);
    auto cause=esp_sleep_get_wakeup_cause();
    return {cause==ESP_SLEEP_WAKEUP_EXT1 ? wakeKey() : Key::none,
            cause==ESP_SLEEP_WAKEUP_UNDEFINED, cause==ESP_SLEEP_WAKEUP_TIMER};
}

bool usbPresent() { return digitalRead(usb); }

void sleepBoard(bool timerWake) {
    Serial.flush();
    auto released=releasedKeys(timerWake);
    for (auto p:outputs) gpio_hold_en(gpio_num_t(p));
    gpio_deep_sleep_hold_en();
    armButtons(released);
    armMinuteTimer();
    esp_deep_sleep_start();
}
