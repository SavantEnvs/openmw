// NIF -> Bullet collision shapes: parse the mesh as apps/niftest does, then build its collision
// shape with NifBullet::BulletNifLoader::load (what the engine, navmeshtool and bulletobjecttool
// do for every loaded mesh; see apps/components_tests/nifloader/testbulletnifloader.cpp).
#include "common.hpp"

#include <components/nif/niffile.hpp>
#include <components/nifbullet/bulletnifloader.hpp>
#include <components/resource/bulletshape.hpp>
#include <components/vfs/pathutil.hpp>

#include <exception>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    FuzzOpenMW::quietLogs();
    Nif::Reader::setWriteNifDebugLog(false);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    try
    {
        Nif::NIFFile file(VFS::Path::Normalized("meshes/fuzz.nif"));
        Nif::Reader reader(file, nullptr);
        reader.parse(FuzzOpenMW::memStream(data, size));
        NifBullet::BulletNifLoader loader;
        std::shared_ptr<Resource::BulletShape> shape = loader.load(Nif::FileView(file));
        (void)shape;
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
