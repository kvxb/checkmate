#pragma once

#include <string>
#include <optional>

struct Diagnostic {
    std::string file_path;
    size_t line{0};              // 1-based
    std::optional<size_t> column; // 1-based, optional
    std::string rule_id;
    std::string severity;        // "error", "warning", "check"
    std::string message;
};
