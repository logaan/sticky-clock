#include <Arduino.h>
#include <SPI.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include "face.h"
#include "panel.h"

namespace {
constexpr int cs = 15, dc = 16, reset = 17, busy = 18, enable = 47;
extern const uint8_t art[] asm("_binary_src_face_bin_start");
uint8_t frame[480][100];

void pixel(int x, int y) {
    frame[479-y][(799-x)/8] &= ~(1 << (x%8));
}

void draw(int index, int x, int y) {
    const auto g = glyphs[index];
    for (int j = 0; j < g.height; ++j)
        for (int i = 0; i < g.width; ++i)
            if (art[g.offset + j*((g.width+7)/8) + i/8] & (128 >> (i%8)))
                pixel(x+i, y+j);
}

void drawBattery(int segments) {
    constexpr int gap=5, width=(800-6*gap)/7;
    constexpr int cap[]={2,1,0,0,1,2};
    for (int i=0; i<segments; ++i) {
        int left=i*(width+gap);
        for (int y=0; y<6; ++y)
            for (int x=cap[y]; x<width-cap[y]; ++x) pixel(left+x,470+y);
    }
}

void drawLife(int hours) {
    constexpr int charging=12, learning=13, estimate=14, hour=15, day=16, zero=17;
    int ids[16], count=0;
    if (hours<=0) ids[count++]=hours<0 ? charging : learning;
    else {
        ids[count++]=estimate;
        char value[12];
        snprintf(value,sizeof(value),"%d",hours<48 ? hours : (hours+12)/24);
        for (const char *c=value; *c; ++c) ids[count++]=zero+*c-'0';
        ids[count++]=hours<48 ? hour : day;
    }
    int width=0;
    for (int i=0; i<count; ++i)
        width+=glyphs[ids[i]].width+(i==0 ? 0 : i==1 ? 12 : 3);
    int x=(800-width)/2;
    for (int i=0; i<count; ++i) {
        if (i) x+=i==1 ? 12 : 3;
        draw(ids[i],x,63+glyphs[ids[i]].top);
        x+=glyphs[ids[i]].width;
    }
}

void render(Face f) {
    memset(frame, 255, sizeof(frame));
    drawBattery(f.batterySegments());
    if (f.cursor>=0) drawLife(f.lifeHours);
    constexpr int oneTrim=glyphs[0].width-glyphs[1].width;
    const int trim[]={0, f.digit(1)==1 ? oneTrim : 0, 0, f.digit(2)==1 ? oneTrim : 0, 0};
    int x = origin+(trim[1]+trim[3])/2;
    for (int i = 0; i < 5; ++i) {
        int col = i < 2 ? i : i-1;
        int g = i == 2 ? 10 : f.digit(col);
        int width = i == 2 ? glyphs[g].width : cell-trim[i];
        draw(g, x+(width-glyphs[g].width)/2, baseline+glyphs[g].top);
        if (i != 2 && col == f.cursor) {
            const int top=baseline+glyphs[g].top;
            const int left=max(0,x-4), right=min(800,x+width+4);
            for (int y=top-6; y<top+glyphs[g].height+6; ++y)
                for (int k=left; k<right; ++k)
                    frame[479-y][(799-k)/8] ^= 1 << (k%8);
        }
        x += width+10;
    }
    if (f.cursor == 4) draw(11, (800-glyphs[11].width)/2, 410);
}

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
    render(f);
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
