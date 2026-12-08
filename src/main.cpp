#include <Arduino.h>
#include <Wire.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <sys/time.h>
#include "panel.h"

namespace {
constexpr int ai=4, up=5, down=6, partialLimit=20;
constexpr uint64_t keys=(1ULL<<ai)|(1ULL<<up)|(1ULL<<down);
RTC_DATA_ATTR Face shown{0,-1}, draft{0,-1};
RTC_DATA_ATTR int partials=partialLimit;
constexpr int outputs[]={45,46,10,39,41,42,47,48};

void board() {
    for (auto p: outputs) {
        auto pin=gpio_num_t(p);
        gpio_set_level(pin,p==45 || p==46);
        gpio_set_direction(pin,GPIO_MODE_OUTPUT);
        gpio_hold_dis(pin);
    }
    gpio_deep_sleep_hold_dis();
    for (int p: {ai,up,down}) {
        rtc_gpio_deinit(gpio_num_t(p));
        pinMode(p,INPUT_PULLUP);
    }
}

int bcd(int n) { return (n/10)*16+n%10; }
int dec(int n) { return (n/16)*10+n%16; }

bool rtcWrite(int seconds) {
    Wire.beginTransmission(0x51);
    Wire.write(2);
    Wire.write(bcd(seconds%60));
    Wire.write(bcd(seconds/60%60));
    Wire.write(bcd(seconds/3600));
    return Wire.endTransmission()==0;
}

int rtcRead() {
    Wire.beginTransmission(0x51);
    Wire.write(2);
    if (Wire.endTransmission(false) || Wire.requestFrom(0x51,3)!=3) return -1;
    int s=Wire.read(), m=dec(Wire.read()&0x7f), h=dec(Wire.read()&0x3f);
    return (s&0x80) || dec(s)>59 || m>59 || h>23 ? -1 : h*3600+m*60+dec(s);
}

int batteryPercent() {
    constexpr uint8_t gauge=0x55, stateOfCharge=0x2c;
    Wire.beginTransmission(gauge);
    Wire.write(stateOfCharge);
    if (Wire.endTransmission(false) || Wire.requestFrom(gauge,2)!=2) return -1;
    int low=Wire.read();
    int percent=low | (Wire.read()<<8);
    return percent<=100 ? percent : -1;
}

void sync(int seconds) {
    timeval tv{seconds,0};
    settimeofday(&tv,nullptr);
}

void sleepClock(bool editing) {
    for (auto p: outputs) gpio_hold_en(gpio_num_t(p));
    gpio_deep_sleep_hold_en();
    for (int p: {ai,up,down}) {
        auto pin=gpio_num_t(p);
        rtc_gpio_init(pin);
        rtc_gpio_set_direction(pin,RTC_GPIO_MODE_INPUT_ONLY);
        rtc_gpio_pullup_en(pin);
        rtc_gpio_pulldown_dis(pin);
    }
    ESP_ERROR_CHECK(esp_sleep_enable_ext1_wakeup(keys,ESP_EXT1_WAKEUP_ANY_LOW));
    if (!editing) {
        timeval tv;
        gettimeofday(&tv,nullptr);
        ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup((60-tv.tv_sec%60)*1000000LL-tv.tv_usec));
    }
    esp_deep_sleep_start();
}
}

void setup() {
    board();
    Serial.begin(115200);
    auto cause=esp_sleep_get_wakeup_cause();
    uint64_t key=cause==ESP_SLEEP_WAKEUP_EXT1 ? esp_sleep_get_ext1_wakeup_status() : 0;
    Wire.begin(1,0,100000);
    int seconds=rtcRead();
    if (seconds>=0) sync(seconds);
    else if (cause==ESP_SLEEP_WAKEUP_UNDEFINED) {
        const char *t=__TIME__;
        seconds=atoi(t)*3600+atoi(t+3)*60+atoi(t+6);
        rtcWrite(seconds);
        sync(seconds);
    }
    int minute=time(nullptr)/60%1440;
    if (key) {
        if (draft.cursor<0) draft={minute,0};
        else if (key&(1ULL<<ai)) draft.cursor=(draft.cursor+1)%5;
        else if (draft.cursor==4) {
            if (key&(1ULL<<up)) {
                minute=draft.minute;
                rtcWrite(minute*60);
                sync(minute*60);
            }
            draft.cursor=-1;
        } else draft.step(key&(1ULL<<up) ? 1 : -1);
    }
    Face current=draft.cursor<0 ? Face{minute,-1} : draft;
    current.battery=batteryPercent();
    Wire.end();
    bool full=partials>=partialLimit;
    if (full || shown.minute!=current.minute || shown.cursor!=current.cursor || shown.batterySegments()!=current.batterySegments()) {
        bool ok=refresh(shown,current,full);
        Serial.printf("%02dh%02d cursor=%d battery=%d %s %s\n",current.minute/60,current.minute%60,current.cursor,current.battery,full?"full":"partial",ok?"ok":"timeout");
        if (ok) { shown=current; partials=full?0:partials+1; }
        else partials=partialLimit;
    }
    Serial.flush();
    unsigned long released=millis();
    while (millis()-released<25) {
        if (!digitalRead(ai) || !digitalRead(up) || !digitalRead(down)) released=millis();
        delay(2);
    }
    sleepClock(draft.cursor>=0 && shown.cursor==draft.cursor && shown.minute==draft.minute);
}

void loop() {}
