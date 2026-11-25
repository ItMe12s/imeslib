#pragma once

#include "shader/Program.hpp"

#include <string>

namespace imeslib {

    geode::Result<vfx::ParamInfos> readDefaults(std::string const& path, Program const& program);
} // namespace imeslib
