#include "zrud/lexer.h"
#include "zrud/parser.h"
#include "zrud/codegen.h"
#include <iostream>
#include <fstream>
#include <string>

using namespace zrud;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: zrudc <input.zrud> [output]\n";
        return 1;
    }

    std::string input_file = argv[1];
    std::string output_file = (argc >= 3) ? argv[2] : "a.out";

    // Read source file
    std::ifstream file(input_file);
    if (!file.is_open()) {
        std::cerr << "Error: cannot open file: " << input_file << "\n";
        return 1;
    }
    std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();

    // Lex
    Lexer lexer(source);
    std::vector<Token> tokens = lexer.tokenize();

    // Check for lexer errors
    for (const auto& tok : tokens) {
        if (tok.type == TokenType::ERROR) {
            std::cerr << "Lexer error at line " << tok.line << ": " << tok.lexeme << "\n";
            return 1;
        }
    }

    // Parse
    Parser parser(std::move(tokens));
    std::vector<StmtPtr> statements = parser.parse();

    // Codegen + emit ELF
    CodeGen codegen;
    codegen.generate(statements, output_file);

    std::cout << "Compiled " << input_file << " -> " << output_file << "\n";
    return 0;
}
