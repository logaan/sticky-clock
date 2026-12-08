#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include "life.h"
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <sys/time.h>
#include "panel.h"
#include "upload_time.h"

namespace {
constexpr int ai=4, up=5, down=6, partialLimit=20;
constexpr uint64_t keys=(1ULL<<ai)|(1ULL<<up)|(1ULL<<down);
RTC_DATA_ATTR Face shown{0,-1}, draft{0,-1};
RTC_DATA_ATTR int partials=partialLimit;
RTC_DATA_ATTR ChargeHistory history;
RTC_DATA_ATTR int clockOffset=0;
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

int bcd(int n) { return (n/10)*16+n%10; }
int dec(int n) { return (n/16)*10+n%16; }

bool rtcInitialize(int seconds) {
    Wire.beginTransmission(0x51);
    Wire.write(2);
    Wire.write(bcd(seconds%60));
    Wire.write(bcd(seconds/60%60));
    Wire.write(bcd(seconds/3600));
    for (int v: {1,6,1,0}) Wire.write(v);
    return Wire.endTransmission()==0;
}

int64_t rtcRead() {
    Wire.beginTransmission(0x51);
    Wire.write(2);
    if (Wire.endTransmission(false) || Wire.requestFrom(0x51,7)!=7) return -1;
    int s=Wire.read(), m=dec(Wire.read()&0x7f), h=dec(Wire.read()&0x3f);
    int day=dec(Wire.read()&0x3f);
    Wire.read();
    int month=dec(Wire.read()&0x1f), year=dec(Wire.read());
    bool validTime=!(s&0x80) && dec(s)<60 && m<60 && h<24;
    if (!validTime || day<1 || day>31 || month<1 || month>12 || year>99) {
        const char *t=__TIME__;
        int seconds=validTime ? h*3600+m*60+dec(s) : atoi(t)*3600+atoi(t+3)*60+atoi(t+6);
        return rtcInitialize(seconds) ? 946684800LL+seconds : -1;
    }
    tm date{};
    date.tm_year=100+year;
    date.tm_mon=month-1;
    date.tm_mday=day;
    date.tm_hour=h;
    date.tm_min=m;
    date.tm_sec=dec(s);
    return mktime(&date);
}

int gaugeWord(uint8_t reg) {
    constexpr uint8_t gauge=0x55;
    Wire.beginTransmission(gauge);
    Wire.write(reg);
    if (Wire.endTransmission(false) || Wire.requestFrom(gauge,2)!=2) return -1;
    int low=Wire.read();
    return low | (Wire.read()<<8);
}

void loadSettings() {
    Preferences p;
    if (!p.begin("clock",false)) return;
    clockOffset=p.getInt("offset",0);
    if (p.isKey("cycle") && p.getBytesLength("cycle")==sizeof(history)) p.getBytes("cycle",&history,sizeof(history));
    p.end();
}

bool saveSettings(bool cycle) {
    Preferences p;
    if (!p.begin("clock",false)) return false;
    bool ok=cycle ? p.putBytes("cycle",&history,sizeof(history))==sizeof(history)
                  : p.putInt("offset",clockOffset)==sizeof(clockOffset);
    p.end();
    return ok;
}

void syncUploadTime() {
    char line[14];
    size_t length=0;
    auto start=millis();
    while (millis()-start<5000) {
        if (!Serial.available()) { delay(2); continue; }
        int c=Serial.read();
        if (c!='\n') {
            if (length<sizeof(line)) line[length++]=c;
            continue;
        }
        if (length<sizeof(line)) {
            line[length]=0;
            int seconds=uploadSeconds(line);
            if (seconds>=0) {
                auto raw=rtcRead();
                if (raw<0) return;
                clockOffset=seconds-raw%86400;
                if (!saveSettings(false)) return;
                Serial.printf("SYNCED %s\n",line+5);
                Serial.flush();
                return;
            }
        }
        length=0;
    }
}

void sync(int64_t seconds) {
    timeval tv{seconds,0};
    settimeofday(&tv,nullptr);
}

void sleepClock() {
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
    timeval tv;
    gettimeofday(&tv,nullptr);
    ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup((60-tv.tv_sec%60)*1000000LL-tv.tv_usec));
    esp_deep_sleep_start();
}
}

void setup() {
    board();
    Serial.begin(115200);
    auto cause=esp_sleep_get_wakeup_cause();
    uint64_t key=cause==ESP_SLEEP_WAKEUP_EXT1 ? esp_sleep_get_ext1_wakeup_status() : 0;
    Wire.begin(1,0,100000);
    pinMode(9,INPUT);
    if (cause==ESP_SLEEP_WAKEUP_UNDEFINED) {
        loadSettings();
        if (digitalRead(9)) syncUploadTime();
    }
    auto now=rtcRead();
    if (now>=0) sync(now+clockOffset);
    int minute=time(nullptr)/60%1440;
    if (key) {
        if (draft.cursor<0) draft={minute,0};
        else if (key&(1ULL<<ai)) draft.cursor=(draft.cursor+1)%5;
        else if (draft.cursor==4) {
            if (key&(1ULL<<up)) {
                minute=draft.minute;
                int64_t raw=now>=0 ? now : time(nullptr)-clockOffset;
                clockOffset=minute*60-raw%86400;
                saveSettings(false);
                sync(raw+clockOffset);
            }
            draft.cursor=-1;
        } else draft.step(key&(1ULL<<up) ? 1 : -1);
    }
    Face current=draft.cursor<0 ? Face{minute,-1} : draft;
    int level=gaugeWord(0x2c);
    current.battery=level<=100 ? level : -1;
    bool usb=digitalRead(9);
    int currentRaw=usb ? gaugeWord(0x0c) : -1;
    constexpr int minChargeCurrentRaw=20;
    bool charging=usb && currentRaw>=0 && int16_t(currentRaw)>=minChargeCurrentRaw;
    if (history.sample(now,current.battery,usb,charging)) saveSettings(true);
    if (current.cursor>=0) current.lifeHours=history.status(now,current.battery,usb,charging);
    Wire.end();
    bool full=partials>=partialLimit;
    if (full || shown.minute!=current.minute || shown.cursor!=current.cursor || shown.batterySegments()!=current.batterySegments() || shown.lifeHours!=current.lifeHours) {
        bool ok=refresh(shown,current,full);
        Serial.printf("%02dh%02d cursor=%d battery=%d usb=%d charging=%d %s %s\n",current.minute/60,current.minute%60,current.cursor,current.battery,usb,charging,full?"full":"partial",ok?"ok":"timeout");
        if (ok) { shown=current; partials=full?0:partials+1; }
        else partials=partialLimit;
    }
    Serial.flush();
    auto pressed=[] { return !digitalRead(ai) || !digitalRead(up) || !digitalRead(down); };
    if (cause!=ESP_SLEEP_WAKEUP_TIMER || pressed()) {
        unsigned long released=millis();
        while (millis()-released<25) {
            if (pressed()) released=millis();
            delay(2);
        }
    }
    sleepClock();
}

void loop() {}
