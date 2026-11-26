#pragma once

#include "shader/Program.hpp"

#include <matjson.hpp>
#include <string>

namespace imeslib {

    geode::Result<vfx::Value> parseParam(Uniform const& u, matjson::Value const& json);
    geode::Result<vfx::ParamInfos> readDefaults(std::string const& path, Program const& program);
} // namespace imeslib
