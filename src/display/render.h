#pragma once
#include <cstdint>
#include "model.h"

using FrameBuffer=uint8_t[480][100];
void renderFace(Face face,const uint8_t *art,FrameBuffer &frame);
