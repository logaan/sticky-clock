#include "display/render.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>

int main() {
    std::ifstream file("src/display/assets/face.bin",std::ios::binary);
    assert(file);
    std::vector<uint8_t> art{std::istreambuf_iterator<char>(file),{}};
    const Face cases[]={{1394,-1,100},{0,0,1,0},{1394,2,23,-1},{720,4,10,380},{73,1,5,26}};
    const uint32_t expected[]={0xc8761f11u,0x8937b052u,0x5513677bu,0x98e48ac9u,0x60603c30u};
    FrameBuffer frame;
    for (unsigned i=0; i<5; ++i) {
        renderFace(cases[i],art.data(),frame);
        uint32_t hash=2166136261;
        for (auto &row:frame) for (auto byte:row) hash=(hash^byte)*16777619u;
        assert(hash==expected[i]);
    }
}
