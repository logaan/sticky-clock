#pragma once
#include "life.h"
#include "display/model.h"

struct Battery {
    int level;
    bool usb, charging;
    static Battery read(bool usb);
    void apply(Face &face, ChargeHistory &history, int64_t now) const;
};
