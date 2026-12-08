#include <cassert>
#include <initializer_list>
#include "../src/model.h"

int main() {
    const int starts[]={13,25,38,50,63,75,88};
    for (int p=-1; p<=100; ++p) {
        int expected=0;
        for (int threshold: starts) expected+=p>=threshold;
        Face f{0,-1,p};
        assert(f.batterySegments()==expected);
    }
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
