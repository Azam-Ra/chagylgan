#pragma once

#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

struct SourceSpan {
  std::size_t begin;
  std::size_t end = -1;
};

struct Diagnostic {
  SourceSpan span;
  std::string message;
};

class DiagnosticCollector {
public:
  void record(Diagnostic diagnostic) {
    history_.push_back(std::move(diagnostic));
  }

  [[nodiscard]] bool has_errors() const noexcept { return !history_.empty(); }

  void print_all(std::ostream &out) const {
    for (const Diagnostic &h : history_) {
      print_diagnostic(out, h);
    }
  }

private:
  std::vector<Diagnostic> history_;

  static inline void print_diagnostic(std::ostream &out,
                               const Diagnostic &diagnostic) {
    out << "error at byte " << diagnostic.span.begin << ": "
        << diagnostic.message << "\n";
  }
};
