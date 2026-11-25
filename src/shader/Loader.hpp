#pragma once

#include "shader/Program.hpp"

#include <string>
#include <string_view>

namespace imeslib {

    geode::Result<Program> compileFile(std::string const& filename, std::string_view shader);
} // namespace imeslib
