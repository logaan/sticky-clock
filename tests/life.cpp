#include <cassert>
#include "battery/life.h"

int main() {
    ChargeHistory h;
    const int64_t start=1700000000, day=86400;
    assert(!h.sample(-1,90,true,true));
    assert(h.sample(start,90,true,true));
    assert(h.status(start,90,true,true)==-1);
    assert(h.status(start,100,true,false)==0);
    assert(h.sample(start+day,100,true,false));
    assert(h.lastCharge==start+day);
    assert(!h.sample(start+day+1,100,true,false));
    assert(h.sample(start+day,80,false,false));
    assert(!h.sample(start+day+120,78,false,false));
    assert(h.status(start+day+120,78,false,false)==0);
    assert(h.status(start+2*day,79,false,false)==0);
    assert(h.status(start+2*day,-1,false,false)==0);
    assert(h.status(start+2*day,76,false,false)==600);
    assert(h.sample(start+2*day,76,true,true));
    assert(h.status(start+4*day,90,true,false)==600);
    assert(h.status(start+4*day,90,true,true)==-1);
    auto restored=h;
    assert(restored.sample(start+4*day,90,false,false));
    assert(restored.status(start+4*day,90,false,false)==0);
    assert(restored.status(start+5*day,80,false,false)==240);
}
