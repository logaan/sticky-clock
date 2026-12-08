#pragma once
#include "model.h"

enum class Key { none, select, up, down };

struct Editor {
    Face draft{0,-1};

    int press(Key key, int minute) {
        if (key==Key::none) return -1;
        if (draft.cursor<0) draft={minute,0};
        else if (key==Key::select) draft.cursor=(draft.cursor+1)%5;
        else if (draft.cursor<4) draft.step(key==Key::up ? 1 : -1);
        else if (key==Key::up) return draft.minute;
        else close();
        return -1;
    }

    void close() { draft.cursor=-1; }
    Face face(int minute) const { return draft.cursor<0 ? Face{minute,-1} : draft; }
};
