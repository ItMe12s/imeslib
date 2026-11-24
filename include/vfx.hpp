#pragma once

#include <Geode/loader/EventExport.hpp>

#define MY_MOD_ID "imes.imeslib"

namespace imeslib::vfx {
    GEODE_EVENT_EXPORT(int, apiVersion, (), ());
}

#undef MY_MOD_ID
