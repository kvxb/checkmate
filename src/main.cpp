#include <iostream>
#include <string>
#include <filesystem>
#include <cstring>
#include "core/pipeline.hpp"
#include "linters/checkstyle_linter.hpp"
#include "linters/checkpatch_linter.hpp"
#include "fixers/java_fixers.hpp"
#include "fixers/c_fixers.hpp"
#include <tree_sitter/api.h>
#include <tree_sitter/tree-sitter-c.h>

extern "C" const TSLanguage* tree_sitter_java(void);

void print_usage() {
    std::cout << "Usage: checkmate --lang <java|c> --path <project_dir> [--in-place | --out-dir <dir>]\n";
}

int main(int argc, char** argv) {
    std::string lang = "";
    std::string project_dir = "";
    std::string out_dir = "";
    bool in_place = false;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
            print_usage();
            return 0;
        } else if (std::strcmp(argv[i], "--lang") == 0 && i + 1 < argc) {
            lang = argv[++i];
        } else if (std::strcmp(argv[i], "--path") == 0 && i + 1 < argc) {
            project_dir = argv[++i];
        } else if (std::strcmp(argv[i], "--in-place") == 0) {
            in_place = true;
        } else if (std::strcmp(argv[i], "--out-dir") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        } else {
            std::cerr << "Unknown or incomplete argument: " << argv[i] << "\n";
            print_usage();
            return 1;
        }
    }

    if (lang.empty() || project_dir.empty()) {
        std::cerr << "Error: --lang and --path are required.\n";
        print_usage();
        return 1;
    }

    if (in_place && !out_dir.empty()) {
        std::cerr << "Error: --in-place and --out-dir are mutually exclusive.\n";
        return 1;
    }

    if (!in_place && out_dir.empty()) {
        std::cerr << "Error: Please specify output destination: --in-place (overwrite existing files) or --out-dir <dir> (output to directory).\n";
        print_usage();
        return 1;
    }

    Pipeline pipeline;
    FixerRegistry registry;

    if (lang == "java") {
        std::filesystem::path exec_path = std::filesystem::canonical("/proc/self/exe").parent_path();
        std::filesystem::path jar_path;
        std::vector<std::filesystem::path> candidate_jars = {
            std::filesystem::current_path() / "tools" / "checkstyle.jar",
            exec_path / "tools" / "checkstyle.jar",
            exec_path.parent_path() / "tools" / "checkstyle.jar",
            std::filesystem::path(project_dir) / "tools" / "checkstyle.jar",
            std::filesystem::path(project_dir) / "checkstyle.jar"
        };
        for (const auto& p : candidate_jars) {
            if (std::filesystem::exists(p)) {
                jar_path = p;
                break;
            }
        }
        if (jar_path.empty()) {
            std::cerr << "Error: checkstyle.jar not found.\n";
            return 1;
        }

        std::filesystem::path config_path = std::filesystem::path(project_dir) / "src/test/resources/checkstyle/checkstyle.xml";
        if (!std::filesystem::exists(config_path)) {
            std::error_code ec;
            for (const auto& entry : std::filesystem::recursive_directory_iterator(project_dir, ec)) {
                if (entry.path().filename() == "checkstyle.xml") {
                    config_path = entry.path();
                    break;
                }
            }
        }
        if (!std::filesystem::exists(config_path)) {
            std::cerr << "Error: checkstyle.xml not found.\n";
            return 1;
        }

        CheckstyleLinter linter(jar_path.string(), config_path.string());
        register_java_fixers(registry);

        pipeline.run(linter, registry, tree_sitter_java(), project_dir, out_dir, in_place);
    } else if (lang == "c") {
        CheckpatchLinter linter;
        register_c_fixers(registry);
        
        pipeline.run(linter, registry, tree_sitter_c(), project_dir, out_dir, in_place);
    } else {
        std::cerr << "Error: Unsupported language: " << lang << "\n";
        return 1;
    }

    return 0;
}
