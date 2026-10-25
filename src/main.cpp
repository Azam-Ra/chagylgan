#include <string>

#include "CodeGenerator.hpp"
#include "Lexer.hpp"
#include "Parser.hpp"

int main(int argc, char *argv[]) {
  DiagnosticCollector dc;

  std::string source = "чыгар(\"Салам, дүйнө!\")";

  Lexer lexer(source);

  Parser parser(std::move(lexer), dc);

  std::expected<std::unique_ptr<Statement>, Diagnostic> ast =
      parser.parse_statement();
  if (!ast) {
      dc.record(ast.error());
  }

  CodeGenerator generator;
  generator.generate(**ast);
  generator.print_IR();

  return 0;
}
