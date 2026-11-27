#pragma once

#include "fx/Registry.hpp"

#include <string>
#include <vector>

namespace imeslib {

    struct Expanded {
        std::vector<std::string> steps;
        std::vector<Program const*> programs;
        std::vector<PassInfo> passes;
        vfx::ParamInfos infos;
    };

    bool isGraph(std::string const& name);
    geode::Result<Expanded> expandGraph(std::string const& name, std::string const& file);
    geode::Result<Expanded> expandPasses(std::vector<vfx::Pass> const& passes, std::string const& mod);
} // namespace imeslib
