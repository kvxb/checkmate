#pragma once

#include <filesystem>
#include <vector>
#include "core/linter.hpp"

class CheckpatchLinter : public Linter {
public:
    std::vector<Diagnostic> run(const std::filesystem::path& project_dir) override;
};
