// Fallout 4 BGSM/BGEM material files: Bgsm::parse, as apps/niftest does for *.bgsm/*.bgem.
#include "common.hpp"

#include <components/bgsm/file.hpp>

#include <exception>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    FuzzOpenMW::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    try
    {
        Bgsm::MaterialFilePtr material = Bgsm::parse(FuzzOpenMW::memStream(data, size));
        (void)material;
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
