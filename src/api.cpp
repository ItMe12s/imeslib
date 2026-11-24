#define GEODE_DEFINE_EVENT_EXPORTS
#include "../include/vfx.hpp"
#include "Program.hpp"

#include <Geode/utils/file.hpp>
#include <map>

using namespace geode::prelude;

namespace imeslib {
    static std::map<std::string, GLuint> programs;
}

int imeslib::vfx::apiVersion() {
    return 1;
}

std::vector<std::string> imeslib::vfx::shaders() {
    std::vector<std::string> names;
    for (auto const& [name, program] : programs)
        names.push_back(name);
    return names;
}

bool imeslib::vfx::detail::isValid(Fx) {
    return false;
}

Result<> imeslib::vfx::detail::load(Mod* caller, std::string name, File shader) {
    auto where = [&](std::string error) {
        return fmt::format("{}: {}", shader.path.string(), error);
    };
    GEODE_UNWRAP_INTO(auto source, file::readString(shader.path).mapErr([&](auto const& e) {
        return where(e);
    }));
    GEODE_UNWRAP_INTO(auto program, compileProgram(source).mapErr(where));

    auto& slot = programs[fmt::format("{}/{}", caller->getID(), name)];
    if (slot) ccGLDeleteProgram(slot);
    slot = program;
    return Ok();
}
