#include <cassert>
#include "../src/calendar.h"

int main() {
    uint8_t r[]={0x59,0x58,0x23,0x29,0,0x02,0x00};
    assert(calendar::timeOfDay(r)==23*3600+58*60+59);
    assert(calendar::daysSince2000(r)==59);
    r[6]=0x01;
    assert(calendar::daysSince2000(r)<0);
    r[6]=0x24;
    assert(calendar::daysSince2000(r)==24*365+6+59);
    r[3]=0x31;
    assert(calendar::daysSince2000(r)<0);
    r[0]=0x1a;
    assert(calendar::timeOfDay(r)<0);
    r[0]=0x80;
    assert(calendar::timeOfDay(r)<0);
    r[5]=0xff;
    assert(calendar::daysSince2000(r)<0);
}
