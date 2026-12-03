// SpeedTree .spt files: Spt::parse, as apps/niftest does for *.spt.
#include "common.hpp"

#include <components/spt/file.hpp>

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
        Spt::SPTFilePtr tree = Spt::parse(FuzzOpenMW::memStream(data, size), "fuzz.spt");
        (void)tree;
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
