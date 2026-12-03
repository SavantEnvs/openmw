// Navmesh tile blobs from the on-disk navmesh.db cache (written by navmeshtool, read back by the
// engine's AsyncNavMeshUpdater): DetourNavigator::deserialize(vector<byte>, PreparedNavMeshData&),
// over components/serialization/binaryreader.hpp. A blob that deserializes is serialized again,
// as the cache writes it back.
#include <components/detournavigator/preparednavmeshdata.hpp>
#include <components/detournavigator/serialization.hpp>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::byte* begin = reinterpret_cast<const std::byte*>(data);
    const std::vector<std::byte> blob(begin, begin + size);
    try
    {
        DetourNavigator::PreparedNavMeshData value;
        if (DetourNavigator::deserialize(blob, value))
            (void)DetourNavigator::serialize(value);
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
