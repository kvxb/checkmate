#include "core/pipeline.hpp"
#include "util/tree_sitter.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>
#include <unordered_map>

void Pipeline::run(
    Linter& linter,
    FixerRegistry& registry,
    const TSLanguage* language,
    const std::filesystem::path& project_dir,
    const std::filesystem::path& output_dir,
    bool in_place
) {
    auto diagnostics = linter.run(project_dir);

    std::unordered_map<std::string, std::vector<Diagnostic>> diagnostics_by_file;
    for (const auto& diag : diagnostics) {
        diagnostics_by_file[diag.file_path].push_back(diag);
    }

    results_.clear();

    for (const auto& [file_path, file_diagnostics] : diagnostics_by_file) {
        FixResult result;
        result.file_path = file_path;
        result.detected = file_diagnostics.size();
        
        fix_file(file_path, project_dir, output_dir, in_place, file_diagnostics, registry, language, result);
        
        result.remaining = result.detected >= result.fixed ? (result.detected - result.fixed) : 0;
        results_.push_back(result);
    }

    print_summary();
}

void Pipeline::fix_file(
    const std::filesystem::path& file_path,
    const std::filesystem::path& project_dir,
    const std::filesystem::path& output_dir,
    bool in_place,
    const std::vector<Diagnostic>& diagnostics,
    FixerRegistry& registry,
    const TSLanguage* language,
    FixResult& result
) {
    auto full_path = project_dir / file_path;
    
    std::ifstream ifs(full_path);
    if (!ifs) return;
    
    std::stringstream buffer;
    buffer << ifs.rdbuf();
    std::string source = buffer.str();
    ifs.close();

    auto parser = make_parser(language);
    auto tree = parse_source(parser.get(), source);
    TSNode root = ts_tree_root_node(tree.get());

    std::vector<TextEdit> all_edits;
    size_t fixed_count = 0;

    for (const auto& diag : diagnostics) {
        auto fixer = registry.get(diag.rule_id);
        if (fixer) {
            auto edits = fixer->fix(diag, root, source);
            if (!edits.empty()) {
                all_edits.insert(all_edits.end(), edits.begin(), edits.end());
                fixed_count++;
            }
        }
    }

    result.fixed = fixed_count;

    if (all_edits.empty()) {
        if (!in_place) {
            auto out_path = output_dir / file_path;
            std::filesystem::create_directories(out_path.parent_path());
            std::ofstream ofs(out_path);
            ofs << source;
        }
        return;
    }

    std::sort(all_edits.begin(), all_edits.end(), [](const TextEdit& a, const TextEdit& b) {
        if (a.start_byte != b.start_byte) {
            return a.start_byte > b.start_byte;
        }
        return a.end_byte > b.end_byte;
    });

    std::vector<TextEdit> valid_edits;
    for (const auto& edit : all_edits) {
        if (edit.start_byte > edit.end_byte || edit.end_byte > source.length()) {
            continue;
        }
        if (valid_edits.empty() || edit.end_byte <= valid_edits.back().start_byte) {
            valid_edits.push_back(edit);
        }
    }

    std::string new_source = source;
    for (const auto& edit : valid_edits) {
        if (edit.start_byte <= new_source.length() && 
            edit.end_byte <= new_source.length() &&
            edit.start_byte <= edit.end_byte) {
            new_source.replace(edit.start_byte, edit.end_byte - edit.start_byte, edit.replacement);
        }
    }

    auto out_path = in_place ? full_path : (output_dir / file_path);
    std::filesystem::create_directories(out_path.parent_path());
    std::ofstream ofs(out_path);
    ofs << new_source;
}

void Pipeline::print_summary() const {
    std::cout << "\nCheckmate Summary:\n";
    std::cout << "--------------------------------------------------------\n";
    printf("%-35s %-10s %-10s %-10s\n", "File", "Detected", "Fixed", "Remaining");
    std::cout << "--------------------------------------------------------\n";
    
    size_t total_detected = 0;
    size_t total_fixed = 0;
    size_t total_remaining = 0;

    for (const auto& res : results_) {
        std::string file = res.file_path.length() > 33 ? "..." + res.file_path.substr(res.file_path.length() - 30) : res.file_path;
        printf("%-35s %-10zu %-10zu %-10zu\n", file.c_str(), res.detected, res.fixed, res.remaining);
        total_detected += res.detected;
        total_fixed += res.fixed;
        total_remaining += res.remaining;
    }

    std::cout << "--------------------------------------------------------\n";
    printf("%-35s %-10zu %-10zu %-10zu\n", "TOTAL", total_detected, total_fixed, total_remaining);
}
