#include <string>
#include <iostream>

#include "CodeGenerator.hpp"
#include "Lexer.hpp"
#include "Parser.hpp"

int main(int argc, char *argv[]) {
  DiagnosticCollector dcollector;

  std::string source = "чыгар(\"Салам, дүйнө!\")";

  Lexer lexer(source);

  Parser parser(std::move(lexer), dcollector);

  std::expected<std::unique_ptr<Statement>, Diagnostic> ast =
      parser.parse_statement();
  if (!ast) {
      dcollector.record(ast.error());
  }

  if (dcollector.has_errors()) {
    dcollector.print_all(std::cerr);
    return EXIT_FAILURE;
  }

  CodeGenerator generator;
  generator.generate(**ast);
  generator.print_IR();

  return 0;
}
