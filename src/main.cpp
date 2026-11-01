#include <array>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>

#include <utf8.h>

#include "CodeGenerator.hpp"
#include "Lexer.hpp"
#include "Parser.hpp"

int main(int argc, char *argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: chag SOURCE\n";
    return EXIT_FAILURE;
  }

  std::ifstream input(argv[1], std::ios::binary);
  if (!input) {
    std::cerr << argv[1] << ": could not open source file\n";
    return EXIT_FAILURE;
  }

  std::string source;
  std::array<char, 4096> buffer;
  while (input.read(buffer.data(), buffer.size())) {
    source.append(buffer.data(), buffer.size());
  }
  source.append(buffer.data(), input.gcount());
  if (input.bad() || !input.eof()) {
    std::cerr << argv[1] << ": could not read source file\n";
    return EXIT_FAILURE;
  }
  if (!utf8::is_valid(source.begin(), source.end())) {
    std::cerr << argv[1] << ": source must be valid UTF-8\n";
    return EXIT_FAILURE;
  }

  DiagnosticCollector dcollector;
  Lexer lexer(std::move(source));
  Parser parser(std::move(lexer), dcollector);
  auto ast = parser.parse_statement();
  if (!ast) {
    dcollector.record(ast.error());
  }

  if (dcollector.has_errors()) {
    dcollector.print_all(std::cerr);
    return EXIT_FAILURE;
  }

  CodeGenerator generator;
  generator.generate(**ast);

  std::ofstream output("output.ll", std::ios::binary);
  if (!output) {
    std::cerr << "output.ll: could not open output file\n";
    return EXIT_FAILURE;
  }
  generator.print_IR(output);
  output.close();
  if (!output) {
    std::cerr << "output.ll: could not write output file\n";
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
