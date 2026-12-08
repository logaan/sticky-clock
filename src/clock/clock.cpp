#include "clock.h"
#include "calendar.h"
#include "device/settings.h"
#include "upload_time.h"
#include <Arduino.h>
#include <Wire.h>
#include <sys/time.h>

namespace {
int bcd(int n) { return n/10*16+n%10; }

bool rtcInitialize(int seconds) {
    Wire.beginTransmission(0x51);
    Wire.write(2);
    Wire.write(bcd(seconds%60));
    Wire.write(bcd(seconds/60%60));
    Wire.write(bcd(seconds/3600));
    for (int v: {1,6,1,0}) Wire.write(v);
    return Wire.endTransmission()==0;
}

int buildTime() {
    const char *t=__TIME__;
    return atoi(t)*3600+atoi(t+3)*60+atoi(t+6);
}

int64_t rtcRead() {
    uint8_t r[7];
    Wire.beginTransmission(0x51);
    Wire.write(2);
    if (Wire.endTransmission(false) || Wire.requestFrom(0x51,7)!=7) return -1;
    for (auto &v:r) v=Wire.read();
    int days=calendar::daysSince2000(r), seconds=calendar::timeOfDay(r);
    if (days>=0 && seconds>=0) return calendar::epoch2000+days*86400LL+seconds;
    if (seconds<0) seconds=buildTime();
    return rtcInitialize(seconds) ? calendar::epoch2000+seconds : -1;
}

int readUpload(char (&line)[14]) {
    size_t length=0;
    auto start=millis();
    while (millis()-start<5000) {
        if (!Serial.available()) { delay(2); continue; }
        int c=Serial.read();
        if (c!='\n') {
            if (length<sizeof(line)) line[length++]=c;
            continue;
        }
        line[13]='\0';
        int seconds=length==13 ? uploadSeconds(line) : -1;
        length=0;
        if (seconds>=0) return seconds;
    }
    return -1;
}

void sync(int64_t seconds) {
    timeval tv{seconds,0};
    settimeofday(&tv,nullptr);
}

}

int64_t Clock::synchronize() const {
    auto raw=rtcRead();
    if (raw>=0) sync(raw+offset);
    return raw;
}

int Clock::minute() const { return time(nullptr)/60%1440; }

bool Clock::setSeconds(int seconds, int64_t raw) {
    if (raw<0) raw=time(nullptr)-offset;
    int next=seconds-raw%86400;
    if (!saveOffset(next)) return false;
    offset=next;
    sync(raw+offset);
    return true;
}

void Clock::acceptUpload() {
    char line[14];
    int seconds=readUpload(line);
    if (seconds<0) return;
    auto raw=rtcRead();
    if (raw>=0 && setSeconds(seconds,raw)) Serial.printf("SYNCED %s\n",line+5);
    Serial.flush();
}
