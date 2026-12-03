// Post-processing technique language (.omwfx, shipped by mods): Fx::Lexer::Lexer, the tokenizer
// Fx::Technique::compile runs over the file. Drives next()/peek() until Eof and, at every '{', the
// jump() block scan the technique parser uses for shader bodies (apps/components_tests/fx/lexer.cpp).
// Fx::Technique itself needs Resource::ImageManager and an OSG state, so this stops at the lexer.
#include <components/fx/lexer.hpp>

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <variant>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string buffer(reinterpret_cast<const char*>(data), size);
    try
    {
        Fx::Lexer::Lexer lexer(buffer);
        // Every token consumes input, so the loop ends at Eof (or a LexerException).
        for (;;)
        {
            Fx::Lexer::Token token = lexer.next();
            if (std::holds_alternative<Fx::Lexer::Eof>(token))
                break;
            if (std::holds_alternative<Fx::Lexer::Open_bracket>(token))
            {
                // jump() expects the head at '{' (the token just consumed) and stops at the matching '}'.
                if (lexer.jump())
                    (void)lexer.getLastJumpBlock();
            }
            (void)lexer.peek();
        }
    }
    // Fx::Technique::compile catches std::runtime_error (components/fx/technique.cpp), which covers
    // LexerException and the std::format_error a lexer error message can raise.
    catch (const std::runtime_error&)
    {
    }
    return 0;
}
