#include <Arduino.h>
#include <Wire.h>
#include "battery/battery.h"
#include "device/board.h"
#include "clock/clock.h"
#include "display/display_state.h"
#include "device/panel.h"
#include "device/settings.h"

namespace {
RTC_DATA_ATTR Clock clockState;
RTC_DATA_ATTR ChargeHistory history;
RTC_DATA_ATTR Editor editor;
RTC_DATA_ATTR DisplayState display;

void restoreSettings() {
    loadSettings(clockState.offset,history);
    if (usbPresent()) clockState.acceptUpload();
}

Face faceForWake(Key key,int64_t now) {
    int minute=clockState.minute();
    int commit=editor.press(key,minute);
    if (commit>=0 && clockState.setSeconds(commit*60,now)) {
        editor.close();
        minute=commit;
    }
    return editor.face(minute);
}

void updateDisplay(Face face,const Battery &battery) {
    Refresh mode=display.next(face);
    if (mode==Refresh::skip) return;
    bool full=mode==Refresh::full;
    bool ok=refresh(display.shown,face,full);
    display.finish(face,mode,ok);
    Serial.printf("%02dh%02d cursor=%d battery=%d usb=%d charging=%d %s %s\n",face.minute/60,face.minute%60,
                  face.cursor,face.battery,battery.usb,battery.charging,full?"full":"partial",ok?"ok":"timeout");
}
}

void setup() {
    Wake wake=startBoard();
    if (wake.cold) restoreSettings();
    auto now=clockState.synchronize();
    Face face=faceForWake(wake.key,now);
    auto battery=Battery::read(usbPresent());
    battery.apply(face,history,now);
    Wire.end();
    updateDisplay(face,battery);
    sleepBoard(wake.timer);
}

void loop() {}
