#pragma once

#include "shader/Program.hpp"
#include "vfx.hpp"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace imeslib {

    struct PassInfo {
        std::string shader;
        Program const* program = nullptr;
        std::string name;
        float scale = 1.f;
        std::vector<std::pair<std::string, size_t>> inputs;
        GLenum filter = GL_LINEAR;
        size_t prev = 0;
    };

    struct Expanded {
        std::vector<PassInfo> passes;
        vfx::ParamInfos infos;
        std::map<std::string, std::vector<std::string>> aliases;
    };

    void clearGraphCache();
    geode::Result<Expanded> expandGraph(std::string const& name, std::string const& file);
    geode::Result<Expanded> expandPasses(std::vector<vfx::Pass> const& passes, std::string const& mod);
} // namespace imeslib
