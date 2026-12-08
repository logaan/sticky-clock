#pragma once
#include "battery/life.h"

void loadSettings(int &offset, ChargeHistory &history);
bool saveOffset(int offset);
void saveHistory(const ChargeHistory &history);
