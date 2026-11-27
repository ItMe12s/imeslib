#pragma once

#include "vfx.hpp"

#include <Geode/cocos/platform/CCGL.h>

namespace imeslib {

    void refreshCapture();
    void releaseCapture(bool deleteNames);
    GLuint gameViewTexture(bool hud);
    GLuint fxOutputTexture(vfx::FxOutput const& output);
} // namespace imeslib
