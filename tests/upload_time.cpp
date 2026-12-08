#include <cassert>
#include "../src/upload_time.h"

int main() {
    assert(uploadSeconds("TIME 00:00:00")==0);
    assert(uploadSeconds("TIME 23:59:59")==86399);
    assert(uploadSeconds("TIME 09:26:31")==9*3600+26*60+31);
    assert(uploadSeconds("TIME 24:00:00")==-1);
    assert(uploadSeconds("TIME 23:60:00")==-1);
    assert(uploadSeconds("TIME 23:59:60")==-1);
    assert(uploadSeconds("TIME 2a:00:00")==-1);
    assert(uploadSeconds("TIME 12:01")==-1);
}
