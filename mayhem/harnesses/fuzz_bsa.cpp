// BSA/BA2 archives (TES3 BSA, TES4/5 compressed BSA, FO4 BA2 general and DX10): the dispatch
// VFS::makeBsaArchive does (Bsa::BSAFile::detectVersion on the header magic, then open), followed
// by extracting every listed file the way bsatool's extract and niftest's readVFS do.
// The archive readers take a path, so the input is written to a private temp file.
#include "common.hpp"

#include <components/bsa/ba2dx10file.hpp>
#include <components/bsa/ba2gnrlfile.hpp>
#include <components/bsa/bsafile.hpp>
#include <components/bsa/compressedbsafile.hpp>

#include <exception>

namespace
{
    template <class T>
    void extractAll(const std::string& path)
    {
        T archive;
        archive.open(path);
        char buf[4096];
        for (const Bsa::BSAFile::FileStruct& file : archive.getList())
        {
            (void)file.name();
            Files::IStreamPtr stream = archive.getFile(&file);
            while (stream && stream->read(buf, sizeof(buf)))
            {
            }
        }
    }
}

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    FuzzOpenMW::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    FuzzOpenMW::TempFile tmp(data, size, ".bsa");
    try
    {
        switch (Bsa::BSAFile::detectVersion(tmp.mPath))
        {
            case Bsa::BsaVersion::Unknown:
                break;
            case Bsa::BsaVersion::Uncompressed:
                extractAll<Bsa::BSAFile>(tmp.mPath);
                break;
            case Bsa::BsaVersion::Compressed:
                extractAll<Bsa::CompressedBSAFile>(tmp.mPath);
                break;
            case Bsa::BsaVersion::BA2GNRL:
                extractAll<Bsa::BA2GNRLFile>(tmp.mPath);
                break;
            case Bsa::BsaVersion::BA2DX10:
                extractAll<Bsa::BA2DX10File>(tmp.mPath);
                break;
        }
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
