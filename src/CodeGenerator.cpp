#include <expected>

#include "AST.hpp"
#include "CodeGenerator.hpp"
#include "Diagnostic.hpp"

std::expected<llvm::Value *, Diagnostic>
CodeGenerator::generate_expression(const Expr &expression) {
  const auto *string_expr = dynamic_cast<const StringExpr *>(&expression);

  if (!string_expr) {
    return std::unexpected(Diagnostic());
  }

  return builder_.CreateGlobalString(string_expr->value_);
}

std::expected<void, Diagnostic>
CodeGenerator::generate_statement(const Statement &statement) {
  // TODO: Introduce visitor pattern
  const auto *print_statement =
      dynamic_cast<const PrintStatement *>(&statement);
  if (!print_statement) {
    return std::unexpected(Diagnostic());
  }

  std::expected<llvm::Value *, Diagnostic> value =
      generate_expression(*print_statement->expression_);
  if (!value) {
      // TODO: implement error propagation
      return std::unexpected(Diagnostic());
  }

  llvm::FunctionType *puts_type = llvm::FunctionType::get(
      builder_.getInt32Ty(), {builder_.getPtrTy()}, false);

  llvm::FunctionCallee puts = module_->getOrInsertFunction("puts", puts_type);

  builder_.CreateCall(puts, {value.value()});

  return {};
}
