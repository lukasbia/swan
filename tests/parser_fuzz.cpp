#include "elang/Lexer.hpp"
#include "elang/parser/Parser.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    std::string source;
    if (size != 0) source.assign(reinterpret_cast<const char*>(data), size);

    elang::Lexer lexer(source, "<parser-fuzz>");
    auto lexed = lexer.tokenize();
    if (lexed.tokens.empty() ||
        lexed.tokens.back().kind != elang::TokenKind::EndOfFile) {
        __builtin_trap();
    }

    elang::parser::Parser parser(std::move(lexed.tokens));
    auto parsed = parser.parse();
    for (const auto& diagnostic : parsed.diagnostics) {
        if (diagnostic.location.offset > source.size()) {
            __builtin_trap();
        }
    }

    // A parser error may leave a partial AST for tooling, but every owned
    // statement and expression must remain safely destructible.
    return 0;
}
