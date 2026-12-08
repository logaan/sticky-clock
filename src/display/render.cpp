#include "render.h"
#include "bitmap.h"
#include "assets/face.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {
struct LifeLabel {
    int ids[16]{};
    int count=0;
    void append(int id) { ids[count++]=id; }
};

LifeLabel lifeLabel(int hours) {
    constexpr int charging=12, learning=13, estimate=14, hour=15, day=16, zero=17;
    LifeLabel label;
    if (hours<=0) { label.append(hours<0 ? charging : learning); return label; }
    label.append(estimate);
    bool days=hours>=48;
    char value[12];
    snprintf(value,sizeof(value),"%d",days ? (hours+12)/24 : hours);
    for (char *c=value; *c; ++c) label.append(zero+*c-'0');
    label.append(days ? day : hour);
    return label;
}

int gapBefore(int i) { return i==0 ? 0 : i==1 ? 12 : 3; }

struct Canvas {
    const uint8_t *art;
    FrameBuffer &frame;

    void pixel(int x,int y);
    void draw(int index,int x,int y);
    void drawLife(const LifeLabel &label);
    void drawBattery(int segments);
    void drawDigits(Face face);
    void invertCell(int x,int width,int glyph);
};

void Canvas::pixel(int x, int y) {
    frame[479-y][(799-x)/8] &= ~(1 << (x%8));
}

void Canvas::draw(int index, int x, int y) {
    const auto g = glyphs[index];
    int bytes=(g.width+7)/8;
    for (int j=0; j<g.height; ++j)
        bitmap::drawRow(frame[479-y-j],x,art+g.offset+j*bytes,bytes);
}

void Canvas::drawBattery(int segments) {
    constexpr int gap=5, width=(800-6*gap)/7;
    constexpr int cap[]={2,1,0,0,1,2};
    for (int i=0; i<segments; ++i) {
        int left=i*(width+gap);
        for (int y=0; y<6; ++y)
            for (int x=cap[y]; x<width-cap[y]; ++x) pixel(left+x,470+y);
    }
}

void Canvas::drawLife(const LifeLabel &label) {
    int width=0;
    for (int i=0; i<label.count; ++i) width+=gapBefore(i)+glyphs[label.ids[i]].width;
    int x=(800-width)/2;
    for (int i=0; i<label.count; ++i) {
        int id=label.ids[i];
        x+=gapBefore(i);
        draw(id,x,63+glyphs[id].top);
        x+=glyphs[id].width;
    }
}

void Canvas::invertCell(int x,int width,int glyph) {
    int top=baseline+glyphs[glyph].top;
    int left=std::max(0,x-4), right=std::min(800,x+width+4);
    for (int y=top-6; y<top+glyphs[glyph].height+6; ++y)
        for (int k=left; k<right; ++k) frame[479-y][(799-k)/8]^=1<<(k%8);
}

void Canvas::drawDigits(Face face) {
    constexpr int oneTrim=glyphs[0].width-glyphs[1].width;
    int trimLeft=face.digit(1)==1 ? oneTrim : 0;
    int trimRight=face.digit(2)==1 ? oneTrim : 0;
    int x=origin+(trimLeft+trimRight)/2;
    const int widths[]={cell,cell-trimLeft,glyphs[10].width,cell-trimRight,cell};
    const int columns[]={0,1,-1,2,3};
    for (int i=0; i<5; ++i) {
        int col=columns[i], width=widths[i];
        int glyph=col<0 ? 10 : face.digit(col);
        draw(glyph,x+(width-glyphs[glyph].width)/2,baseline+glyphs[glyph].top);
        if (col>=0 && col==face.cursor) invertCell(x,width,glyph);
        x+=width+10;
    }
}
}

void renderFace(Face face,const uint8_t *art,FrameBuffer &frame) {
    memset(frame,255,sizeof(frame));
    Canvas canvas{art,frame};
    canvas.drawBattery(face.batterySegments());
    if (face.cursor>=0) canvas.drawLife(lifeLabel(face.lifeHours));
    canvas.drawDigits(face);
    if (face.cursor==4) canvas.draw(11,(800-glyphs[11].width)/2,410);
}
