#pragma once
#include "model.h"

enum class Refresh { skip, partial, full };

struct DisplayState {
    static constexpr int limit=20;
    Face shown{0,-1};
    int partials=limit;

    Refresh next(Face f) const {
        if (partials>=limit) return Refresh::full;
        return shown.minute==f.minute && shown.cursor==f.cursor &&
               shown.batterySegments()==f.batterySegments() && shown.lifeHours==f.lifeHours
               ? Refresh::skip : Refresh::partial;
    }

    void finish(Face f, Refresh mode, bool ok) {
        if (!ok) { partials=limit; return; }
        shown=f;
        partials=mode==Refresh::full ? 0 : partials+1;
    }
};
