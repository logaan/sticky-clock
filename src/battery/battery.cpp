#include "battery.h"
#include "device/settings.h"
#include <Wire.h>

namespace {
int gaugeWord(uint8_t reg) {
    constexpr uint8_t gauge=0x55;
    Wire.beginTransmission(gauge);
    Wire.write(reg);
    if (Wire.endTransmission(false) || Wire.requestFrom(gauge,2)!=2) return -1;
    int low=Wire.read();
    return low | (Wire.read()<<8);
}

}
Battery Battery::read(bool usb) {
    int level=gaugeWord(0x2c);
    int current=usb ? gaugeWord(0x0c) : -1;
    constexpr int minChargeCurrentRaw=20;
    return {level<=100 ? level : -1,usb,current>=0 && int16_t(current)>=minChargeCurrentRaw};
}

void Battery::apply(Face &face, ChargeHistory &history, int64_t now) const {
    face.battery=level;
    if (history.sample(now,level,usb,charging)) saveHistory(history);
    if (face.cursor>=0) face.lifeHours=history.status(now,level,usb,charging);
}
