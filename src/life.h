#pragma once
#include <stdint.h>

struct ChargeHistory {
    int64_t started=0;
    int percent=-1;
    int powered=-1;
    int savedHours=0;
    int64_t lastCharge=0;
    bool wasCharging=false;

    int estimate(int64_t now, int level) const {
        int drop=percent-level;
        if (started<=0 || level<0 || drop<2 || now-started<3600) return 0;
        return ((now-started)*100+1800*drop)/(3600*drop);
    }

    bool sample(int64_t now, int level, bool usb, bool charging) {
        if (now<=0 || level<0) return false;
        bool transition=charging!=wasCharging;
        if (wasCharging || charging) lastCharge=now;
        wasCharging=charging;
        if (powered==usb && now>=started) return transition;
        if (usb && powered==0) savedHours=estimate(now,level);
        started=now;
        percent=level;
        powered=usb;
        return true;
    }

    int status(int64_t now, int level, bool usb, bool charging) const {
        if (charging) return -1;
        return usb ? savedHours : estimate(now,level);
    }
};
