#include <Arduino.h>
#include <SPI.h>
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

void drawBattery(int percent) {
    char label[5]="--%";
    if (percent>=0) snprintf(label,sizeof(label),"%d%%",percent);
    int right=784;
    for (int i=strlen(label)-1; i>=0; --i) {
        char c=label[i];
        int index=12+(c=='%' ? 10 : c=='-' ? 11 : c-'0');
        right-=glyphs[index].width;
        draw(index,right,40+glyphs[index].top);
        right-=2;
    }
    int left=right-46;
    for (int y=0; y<20; ++y) {
        for (int x=0; x<35; ++x) {
            bool border=x<2 || x>=33 || y<2 || y>=18;
            bool fill=y>=4 && y<16 && x>=4 && x<4+(27*percent+50)/100;
            if (border || fill) pixel(left+x,19+y);
        }
        if (y>=6 && y<14)
            for (int x=35; x<39; ++x) pixel(left+x,19+y);
    }
}

void render(Face f) {
    memset(frame, 255, sizeof(frame));
    drawBattery(f.battery);
    int x = origin;
    for (int i = 0; i < 5; ++i) {
        int col = i < 2 ? i : i-1;
        int g = i == 2 ? 10 : f.digit(col);
        int width = i == 2 ? glyphs[g].width : cell;
        draw(g, x+(width-glyphs[g].width)/2, baseline+glyphs[g].top);
        if (i != 2 && col == f.cursor)
            for (int j = baseline+12; j < baseline+18; ++j)
                for (int k = x; k < x+width; ++k) pixel(k,j);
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
    auto start = millis();
    while (digitalRead(busy)) {
        if (millis()-start > 8000) return false;
        delay(3);
    }
    return true;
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
