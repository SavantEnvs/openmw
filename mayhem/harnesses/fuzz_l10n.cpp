// Mod-supplied localisation bundles (l10n/<context>/<lang>.yaml): L10n::MessageBundles::load parses
// the YAML and compiles every value as an ICU MessageFormat pattern; formatMessage then formats each
// one, as the Lua `core.l10n` API does (apps/components_tests/lua/testl10n.cpp).
// The input's top-level keys are read with yaml-cpp only to know which keys to format.
#include "common.hpp"

#include <components/l10n/messagebundles.hpp>

#include <unicode/locid.h>
#include <yaml-cpp/yaml.h>

#include <exception>
#include <map>
#include <sstream>
#include <string>
#include <vector>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    FuzzOpenMW::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string text(reinterpret_cast<const char*>(data), size);
    try
    {
        icu::Locale en("en");
        icu::Locale fallback("en");
        L10n::MessageBundles bundles({ en }, fallback);
        std::istringstream in(text);
        bundles.load(in, en);

        std::vector<std::string> keys;
        YAML::Node root = YAML::Load(text);
        if (root.IsMap())
            for (const auto& kv : root)
                if (kv.first.IsScalar())
                    keys.push_back(kv.first.as<std::string>());

        const std::map<std::string, icu::Formattable> args{ { "count", icu::Formattable(int32_t(3)) },
            { "name", icu::Formattable("fuzz") }, { "value", icu::Formattable(1.5) } };
        for (const std::string& key : keys)
        {
            (void)bundles.formatMessage(key, {});
            (void)bundles.formatMessage(key, args);
        }
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
