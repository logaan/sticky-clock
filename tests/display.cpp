#include <cassert>
#include "display/display_state.h"

int main() {
    DisplayState state;
    Face f{0,-1,100};
    assert(state.next(f)==Refresh::full);
    state.finish(f,Refresh::full,true);
    f.battery=99;
    assert(state.next(f)==Refresh::skip);
    for (int i=0; i<20; ++i) {
        ++f.minute;
        assert(state.next(f)==Refresh::partial);
        state.finish(f,Refresh::partial,true);
    }
    assert(state.next(f)==Refresh::full);
    state.finish(f,Refresh::full,true);
    f.cursor=0;
    assert(state.next(f)==Refresh::partial);
    state.finish(f,Refresh::partial,false);
    assert(state.shown.cursor==-1 && state.next(f)==Refresh::full);
}
