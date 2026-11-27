#pragma once

#include "shader/Program.hpp"

#include <cstdint>
#include <fmt/format.h>
#include <map>
#include <string>
#include <string_view>

namespace imeslib {

    // Types
    struct Shader {
        std::string file;
        Program program;
        bool graph = false;
        uint32_t loads = 0;
    };

    // Registry
    inline std::map<std::string, Shader> registry;

    inline bool isGraph(std::string const& name) {
        auto entry = registry.find(name);
        return entry != registry.end() && entry->second.graph;
    }

    inline std::string qualify(std::string const& shader, std::string_view mod) {
        return shader.contains('/') ? shader : fmt::format("{}/{}", mod, shader);
    }

    inline std::string_view modOf(std::string_view name) {
        return name.substr(0, name.find('/'));
    }
} // namespace imeslib
