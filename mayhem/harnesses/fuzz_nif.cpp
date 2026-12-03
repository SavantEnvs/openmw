// NIF/KF mesh parser: what apps/niftest does for each file (Nif::Reader::parse), plus walking
// the parsed record tree via Nif::FileView.
#include "common.hpp"

#include <components/nif/niffile.hpp>
#include <components/nif/record.hpp>
#include <components/vfs/pathutil.hpp>

#include <exception>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    FuzzOpenMW::quietLogs();
    // Set once here and never changed per input.
    Nif::Reader::setWriteNifDebugLog(false);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    try
    {
        Nif::NIFFile file(VFS::Path::Normalized("fuzz.nif"));
        Nif::Reader reader(file, nullptr);
        reader.parse(FuzzOpenMW::memStream(data, size));
        Nif::FileView view(file);
        for (std::size_t i = 0; i < view.numRoots(); ++i)
            (void)view.getRoot(i);
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
