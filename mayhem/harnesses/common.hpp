// Shared helpers for the OpenMW fuzz harnesses (mayhem/ layer, not upstream code).
#pragma once
#include <components/debug/debuglog.hpp>

#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <unistd.h>

namespace FuzzOpenMW
{
    // Only errors are logged; set once at start-up and never changed by an input.
    inline void quietLogs()
    {
        Log::sMinDebugLevel = Debug::Error;
    }

    // A bounds-checked std::istream over a private copy of the fuzz input (std::stringbuf rejects
    // seeks outside the buffer, like the file streams the engine reads mod data through).
    inline std::unique_ptr<std::istream> memStream(const uint8_t* data, size_t size)
    {
        return std::make_unique<std::istringstream>(
            std::string(reinterpret_cast<const char*>(data), size), std::ios::in | std::ios::binary);
    }

    // Some upstream entry points take a path: write the input to a private temp file.
    struct TempFile
    {
        TempFile(const uint8_t* data, size_t size, const char* suffix)
        {
            const char* dir = std::getenv("TMPDIR");
            mPath = std::string(dir && *dir ? dir : "/tmp") + "/openmw-fuzz-XXXXXX" + suffix;
            int fd = mkstemps(mPath.data(), static_cast<int>(std::char_traits<char>::length(suffix)));
            if (fd < 0)
                std::abort();
            size_t off = 0;
            while (off < size)
            {
                ssize_t n = write(fd, data + off, size - off);
                if (n <= 0)
                    std::abort();
                off += static_cast<size_t>(n);
            }
            close(fd);
        }
        ~TempFile() { unlink(mPath.c_str()); }
        std::string mPath;
    };
}
