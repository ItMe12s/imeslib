#pragma once

#include "shader/Program.hpp"

#include <initializer_list>
#include <matjson.hpp>
#include <string>
#include <string_view>

namespace imeslib {

    geode::Result<> checkFields(matjson::Value const& json, std::initializer_list<std::string_view> known);
    geode::Result<matjson::Value> readJsonFile(std::string const& path);
    geode::Result<GLenum> readFilter(matjson::Value const& json);
    geode::Result<vfx::Value> parseParam(Uniform const& u, matjson::Value const& json);
    geode::Result<vfx::ParamInfos> readDefaults(std::string const& path, Program& program);
} // namespace imeslib
