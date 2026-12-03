// TES4+ plugins (Oblivion/Skyrim/Fallout 3/NV/4 .esm/.esp, incl. zlib-compressed records):
// apps/esmtool's own TES4 loader (EsmTool::loadTes4: ESM4::Reader + ESM4::ReaderUtils::readAll,
// dispatching every supported record type to its ESM4::X::load) in quiet mode.
// loadTes4 takes an std::ifstream, so the input is written to a private temp file.
#include "common.hpp"

#include "../../apps/esmtool/arguments.hpp"
#include "../../apps/esmtool/tes4.hpp"

#include <exception>
#include <iostream>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    FuzzOpenMW::quietLogs();
    // loadTes4 prints a banner and its caught errors to std::cout; silence it once for the run.
    std::cout.setstate(std::ios::failbit);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    FuzzOpenMW::TempFile tmp(data, size, ".esp");
    EsmTool::Arguments info;
    info.quiet_given = true;
    info.mode = "dump";
    info.encoding = "win1252";
    info.filename = tmp.mPath;
    try
    {
        auto stream = std::make_unique<std::ifstream>(info.filename, std::ios::binary);
        EsmTool::loadTes4(info, std::move(stream));
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
