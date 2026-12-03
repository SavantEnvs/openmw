// MWScript compiler (scripts come from plugin SCPT records and dialogue result text): the same
// Scanner + FileParser setup as apps/openmw_tests/mwscript/testscripts.cpp and OpenCS's script
// checker, with the full stock instruction set (Compiler::registerExtensions).
#include "common.hpp"

#include <components/compiler/context.hpp>
#include <components/compiler/errorhandler.hpp>
#include <components/compiler/exception.hpp>
#include <components/compiler/extensions.hpp>
#include <components/compiler/extensions0.hpp>
#include <components/compiler/fileparser.hpp>
#include <components/compiler/scanner.hpp>
#include <components/esm/refid.hpp>

#include <exception>
#include <sstream>

namespace
{
    class FuzzContext : public Compiler::Context
    {
    public:
        bool canDeclareLocals() const override { return true; }
        char getGlobalType(const std::string& name) const override { return name == "gamehour" ? 'f' : ' '; }
        std::pair<char, bool> getMemberType(const std::string&, const ESM::RefId&) const override
        {
            return { ' ', false };
        }
        bool isId(const ESM::RefId& name) const override { return name == "player"; }
    };

    class FuzzErrorHandler : public Compiler::ErrorHandler
    {
        void report(const std::string&, const Compiler::TokenLoc&, Compiler::ErrorHandler::Type) override {}
        void report(const std::string&, Compiler::ErrorHandler::Type) override {}
    };

    // Built once: the instruction table is read-only after registration.
    Compiler::Extensions* sExtensions = nullptr;
}

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    FuzzOpenMW::quietLogs();
    sExtensions = new Compiler::Extensions;
    Compiler::registerExtensions(*sExtensions);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    FuzzContext context;
    context.setExtensions(sExtensions);
    FuzzErrorHandler errorHandler;
    Compiler::FileParser parser(errorHandler, context);
    std::istringstream input(std::string(reinterpret_cast<const char*>(data), size));
    try
    {
        Compiler::Scanner scanner(errorHandler, input, context.getExtensions());
        scanner.scan(parser);
        if (errorHandler.isGood())
        {
            (void)parser.getProgram();
            (void)parser.getLocals();
        }
    }
    catch (const Compiler::SourceException&)
    {
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
