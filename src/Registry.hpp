#pragma once

#include "../include/vfx.hpp"
#include "Program.hpp"

#include <map>
#include <string>
#include <vector>

namespace imeslib {

    // Types
    struct Shader {
        std::string file;
        Program program;
    };

    struct Slot {
        std::string shader;
        geode::Mod* owner = nullptr;
        vfx::Params params;
        std::vector<vfx::Target> targets;
        bool shown = false;
        uint32_t gen = 0;
        bool alive = false;
        uint64_t created = 0;
        float time = 0.f;
        float delta = 0.f;
    };

    // Registry
    inline std::map<std::string, Shader> registry;
    inline std::vector<Slot> slots;

    inline Slot* find(vfx::Fx fx) {
        if (fx.id == 0 || fx.id > slots.size()) return nullptr;
        auto& slot = slots[fx.id - 1];
        return slot.alive && slot.gen == fx.gen ? &slot : nullptr;
    }

    // Capture
    void refreshCapture();
    void releaseCapture(bool deleteNames);

    // Params
    void uploadParams(Slot const& slot, Program const& program);
} // namespace imeslib
