#include <cassert>
#include "display/editor.h"

int main() {
    Editor editor;
    assert(editor.press(Key::up,1439)<0);
    assert(editor.draft.minute==1439 && editor.draft.cursor==0);
    editor.press(Key::select,0);
    editor.press(Key::up,0);
    assert(editor.draft.minute==20*60+59);
    for (int i=0; i<3; ++i) editor.press(Key::select,0);
    assert(editor.press(Key::up,0)==editor.draft.minute);
    assert(editor.draft.cursor==4);
    editor.close();
    assert(editor.face(10).minute==10);
    editor.press(Key::down,100);
    editor.press(Key::up,100);
    for (int i=0; i<4; ++i) editor.press(Key::select,0);
    assert(editor.press(Key::down,0)<0);
    assert(editor.face(101).minute==101 && editor.face(101).cursor==-1);
}
