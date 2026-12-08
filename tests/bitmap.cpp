#include <array>
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
#include "display/bitmap.h"
#include "display/assets/face.h"

int main() {
    std::ifstream file("src/display/assets/face.bin",std::ios::binary);
    assert(file);
    std::vector<uint8_t> art{std::istreambuf_iterator<char>(file),{}};
    for (auto g:glyphs) {
        int bytes=(g.width+7)/8;
        for (int offset=0; offset<8; ++offset) {
            for (int x:{offset,800-g.width-offset}) {
                for (int y=0; y<g.height; ++y) {
                    std::array<uint8_t,100> actual;
                    actual.fill(y%2 ? 0xaa : 0xff);
                    auto expected=actual;
                    const auto *row=&art.at(g.offset+y*bytes);
                    for (int i=0; i<g.width; ++i)
                        if (row[i/8]&(128>>(i%8))) expected[99-(x+i)/8]&=~(1<<((x+i)%8));
                    bitmap::drawRow(actual.data(),x,row,bytes);
                    assert(actual==expected);
                }
            }
        }
    }
}
