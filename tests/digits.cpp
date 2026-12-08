#include <cassert>
#include <initializer_list>
#include "display/model.h"

int main() {
    const int lastPercent[]={3,6,10,13,16,20,23};
    int first=0;
    for (int count=1; count<=7; ++count) {
        for (; first<=lastPercent[count-1]; ++first) {
            Face f{0,-1,first};
            assert(f.batterySegments()==count);
        }
    }
    for (int p=first; p<=100; ++p) {
        Face f{0,-1,p};
        assert(f.batterySegments()==0);
    }
    Face unknown{0,-1};
    assert(unknown.batterySegments()==0);
    for (int t=0; t<1440; ++t) {
        for (int column=0; column<4; ++column) {
            Face original{t,column};
            for (int direction : {-1,1}) {
                Face f=original;
                f.step(direction);
                assert(f.minute>=0 && f.minute<1440);
                for (int i=0; i<4; ++i)
                    assert((f.digit(i)!=original.digit(i))==(i==column));
                f.step(-direction);
                assert(f.minute==t);
            }
        }
    }
}
