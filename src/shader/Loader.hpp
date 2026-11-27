#pragma once

#include "shader/Program.hpp"

#include <string>
#include <string_view>

namespace imeslib {

    extern bool reloading;

    geode::Result<Program> compileFile(std::string const& filename, std::string_view shader);
    geode::Result<Program const*> compiled(std::string const& name);
} // namespace imeslib
