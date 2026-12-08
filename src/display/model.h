#pragma once
struct Face {
    int minute;
    int cursor;
    int battery = -1;
    int lifeHours = 0;
    int batterySegments() const {
        constexpr int daysPerCharge=30;
        if (battery<0) return 0;
        int daysLeft=(battery*daysPerCharge+99)/100;
        return daysLeft>7 ? 0 : daysLeft==0 ? 1 : daysLeft;
    }
    int digit(int i) const {
        const int values[] = {minute / 600, minute / 60 % 10, minute % 60 / 10, minute % 10};
        return values[i];
    }
    void step(int direction) {
        const int counts[] = {digit(1) <= 3 ? 3 : 2, digit(0) == 2 ? 4 : 10, 6, 10};
        const int units[] = {600, 60, 10, 1};
        int old = digit(cursor), n = counts[cursor];
        minute += ((old + direction + n) % n - old) * units[cursor];
    }
};
