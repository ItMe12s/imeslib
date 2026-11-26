#pragma once

#include "fx/Registry.hpp"

#include <Geode/Result.hpp>
#include <string>

namespace imeslib {

    geode::Result<MaterialProgram> takeMaterial(std::string const& shader);
    bool applyMaterial(vfx::Fx fx, Slot& slot, cocos2d::CCNode* node);
    void restoreMaterial(vfx::Fx fx, Slot const& slot, cocos2d::CCNode* node);
    void releaseMaterial(vfx::Fx fx, Slot& slot);
    void uploadMaterial(Slot const& slot);
    void dropMaterials(bool deleteNames);
    void rebuildMaterials();
    void flushMaterials(std::string const& shader);
} // namespace imeslib
