#pragma once

#include <string>
#include <optional>

struct Diagnostic {
    std::string file_path;
    size_t line{0};
    std::optional<size_t> column;
    std::string rule_id;
    std::string message;
};
