#include "settings.h"
#include <Preferences.h>

void loadSettings(int &offset, ChargeHistory &history) {
    Preferences p;
    if (!p.begin("clock",false)) return;
    offset=p.getInt("offset",0);
    if (p.isKey("cycle") && p.getBytesLength("cycle")==sizeof(history))
        p.getBytes("cycle",&history,sizeof(history));
}

bool saveOffset(int offset) {
    Preferences p;
    return p.begin("clock",false) && p.putInt("offset",offset)==sizeof(offset);
}

void saveHistory(const ChargeHistory &history) {
    Preferences p;
    if (p.begin("clock",false)) p.putBytes("cycle",&history,sizeof(history));
}
