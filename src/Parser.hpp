#pragma once

#include <expected>
#include <memory>

#include "AST.hpp"
#include "Diagnostic.hpp"
#include "Lexer.hpp"
#include "Token.hpp"

class Parser {
public:
  explicit Parser(Lexer lexer, DiagnosticCollector &dcollector)
      : lexer_(std::move(lexer)), dcollector_(dcollector) {
    advance();
  }

  std::expected<std::unique_ptr<Statement>, Diagnostic> parse_statement() {
    if (current_.kind == TokenKind::Chygar) {
      advance();
      return parse_chygar_statement();
    } else {
      return std::unexpected(Diagnostic());
    }
  }

private:
  Lexer lexer_;
  Token current_;
  DiagnosticCollector &dcollector_;

  void advance() {
    std::expected<Token, Diagnostic> new_token = lexer_.next_token();
    if (!new_token) {
      dcollector_.record(new_token.error());
      advance();
    }

    current_ = new_token.value();
  }

  std::expected<void, Diagnostic> consume_expected(TokenKind expected) {
    if (current_.kind != expected) {
      return std::unexpected(
          Diagnostic({lexer_.get_pos_()}, "Parser: Unexpected token"));
    }

    advance();
    return {};
  }

  std::unique_ptr<Statement> parse_chygar_statement() {
    std::expected<void, Diagnostic> lparen =
        consume_expected(TokenKind::LeftParen);
    if (!lparen) {
      dcollector_.record(lparen.error());
    }

    // TODO: we don't know whether a string is provided in valid form
    // yes, it is handled by dcollector, but it is not quite intuitive
    std::unique_ptr<Statement> str_expr = std::make_unique<PrintStatement>(
        std::make_unique<StringExpr>(current_.value));
    std::expected<void, Diagnostic> str = consume_expected(TokenKind::String);
    if (!str) {
      dcollector_.record(str.error());
    }

    std::expected<void, Diagnostic> rparen =
        consume_expected(TokenKind::RightParen);
    if (!rparen) {
      dcollector_.record(rparen.error());
    }

    return str_expr;
  }
};
