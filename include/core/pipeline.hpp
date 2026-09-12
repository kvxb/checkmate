#pragma once

#include <filesystem>
#include <string>
#include <vector>
#include "diagnostic.hpp"
#include "fixer.hpp"
#include "linter.hpp"

struct FixResult {
    std::string file_path;
    size_t detected{0};
    size_t fixed{0};
    size_t remaining{0};
};

class Pipeline {
public:
    void run(
        Linter& linter,
        FixerRegistry& registry,
        const TSLanguage* language,
        const std::filesystem::path& project_dir,
        const std::filesystem::path& output_dir,  // empty means in-place
        bool in_place
    );

private:
    void fix_file(
        const std::filesystem::path& file_path,
        const std::filesystem::path& project_dir,
        const std::filesystem::path& output_dir,
        bool in_place,
        const std::vector<Diagnostic>& diagnostics,
        FixerRegistry& registry,
        const TSLanguage* language,
        FixResult& result
    );

    std::vector<FixResult> results_;
    void print_summary() const;
};
