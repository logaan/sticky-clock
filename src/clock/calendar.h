#pragma once
#include <cstdint>

namespace calendar {
constexpr int64_t epoch2000=946684800;
constexpr int daysPerMonth[]={31,28,31,30,31,30,31,31,30,31,30,31};

inline int decimal(uint8_t bcd) {
    int tens=bcd>>4, ones=bcd&15;
    return tens>9 || ones>9 ? -1 : tens*10+ones;
}

inline int timeOfDay(const uint8_t *r) {
    int s=decimal(r[0]&0x7f), m=decimal(r[1]&0x7f), h=decimal(r[2]&0x3f);
    if ((r[0]&0x80) || s<0 || s>59 || m<0 || m>59 || h<0 || h>23) return -1;
    return h*3600+m*60+s;
}

inline int monthLength(int year, int month) {
    return daysPerMonth[month-1]+(month==2 && year%4==0);
}

inline int daysSince2000(const uint8_t *r) {
    int day=decimal(r[3]&0x3f), month=decimal(r[5]&0x1f), year=decimal(r[6]);
    if (year<0 || month<1 || month>12) return -1;
    if (day<1 || day>monthLength(year,month)) return -1;
    int days=365*year+(year+3)/4+day-1;
    for (int m=1; m<month; ++m) days+=monthLength(year,m);
    return days;
}
}
