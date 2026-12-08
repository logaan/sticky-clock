#include <cassert>
#include <initializer_list>
#include "../src/model.h"

int main() {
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
