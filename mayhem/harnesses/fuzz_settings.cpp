// settings.cfg parser (Settings::SettingsFileParser::loadSettingsFile), as
// apps/components_tests/settings/parser.cpp. Only the plain form: the base64-encoded form decodes
// through the bundled extern/Base64/Base64.h, which hits a UBSan halt (Base64.h:111) on almost any
// input and would stop every run before the settings parser itself is explored.
// It takes a path, so the input is written to a private temp file.
#include "common.hpp"

#include <components/settings/parser.hpp>

#include <exception>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    FuzzOpenMW::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    FuzzOpenMW::TempFile tmp(data, size, ".cfg");
    try
    {
        Settings::SettingsFileParser parser;
        Settings::CategorySettingValueMap map;
        parser.loadSettingsFile(tmp.mPath, map, false, false);
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
