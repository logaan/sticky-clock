#pragma once
#include <cstdint>

struct Clock {
    int offset=0;
    int64_t synchronize() const;
    bool setSeconds(int seconds, int64_t raw);
    void acceptUpload();
    int minute() const;
};
