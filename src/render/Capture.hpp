#pragma once

#include <Geode/cocos/platform/CCGL.h>

namespace imeslib {

    void refreshCapture();
    void releaseCapture(bool deleteNames);
    GLuint gameViewTexture(bool hud);
} // namespace imeslib
