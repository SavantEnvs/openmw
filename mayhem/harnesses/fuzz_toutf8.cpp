// Legacy codepage <-> UTF-8 transcoding applied to every string read from plugin files
// (ToUTF8::Utf8Encoder / StatelessUtf8Encoder, see apps/components_tests/toutf8/toutf8.cpp).
// The first input byte picks the source codepage; the rest is the text.
#include "common.hpp"

#include <components/toutf8/toutf8.hpp>

#include <exception>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    FuzzOpenMW::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1)
        return -1;
    const ToUTF8::FromType type = static_cast<ToUTF8::FromType>(data[0] % 4);
    const std::string input(reinterpret_cast<const char*>(data + 1), size - 1);
    try
    {
        ToUTF8::Utf8Encoder encoder(type);
        const std::string utf8(encoder.getUtf8(input));
        // getLegacyEnc's input is UTF-8 by contract (the engine converts its own UTF-8 strings back
        // when writing plugins/saves), so it only gets what getUtf8 produced.
        (void)encoder.getLegacyEnc(utf8);

        ToUTF8::StatelessUtf8Encoder stateless(type);
        std::string buffer;
        (void)stateless.getUtf8(input, ToUTF8::BufferAllocationPolicy::UseGrowFactor, buffer);
        std::string buffer2;
        (void)stateless.getLegacyEnc(utf8, ToUTF8::BufferAllocationPolicy::FitToRequiredSize, buffer2);
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
