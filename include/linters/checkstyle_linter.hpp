#pragma once

#include <filesystem>
#include <vector>
#include "core/linter.hpp"

class CheckstyleLinter : public Linter {
    std::filesystem::path jar_path_;
    std::filesystem::path config_path_;
public:
    CheckstyleLinter(std::filesystem::path jar, std::filesystem::path config)
        : jar_path_(std::move(jar)), config_path_(std::move(config)) {}

    std::vector<Diagnostic> run(const std::filesystem::path& project_dir) override;
};
