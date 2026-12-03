// YAML exposed to mod scripts (markup.decodeYaml / markup.loadYaml): LuaUtil::loadYaml converts the
// document to Lua values (components/lua/yamlloader.cpp over yaml-cpp), as
// apps/components_tests/lua/testyaml.cpp. A fresh sol::state per input, so nothing carries over.
#include <components/lua/yamlloader.hpp>

#include <sol/sol.hpp>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string text(reinterpret_cast<const char*>(data), size);
    try
    {
        sol::state lua;
        sol::object result = LuaUtil::loadYaml(text, lua);
        // An empty or null document yields sol::nil, an object bound to no lua_State: only query
        // the type of a value that holds a reference.
        if (result.valid())
            (void)result.get_type();
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
