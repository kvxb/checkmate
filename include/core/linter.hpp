#pragma once

#include <vector>
#include <filesystem>
#include "diagnostic.hpp"

class Linter {
public:
    virtual ~Linter() = default;
    virtual std::vector<Diagnostic> run(const std::filesystem::path& project_dir) = 0;
};
