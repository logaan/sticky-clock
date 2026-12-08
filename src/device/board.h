#pragma once
#include "display/editor.h"

struct Wake {
    Key key;
    bool cold, timer;
};

Wake startBoard();
bool usbPresent();
void sleepBoard(bool timerWake);
