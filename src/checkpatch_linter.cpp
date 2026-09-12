#include "linters/checkpatch_linter.hpp"
#include "util/process.hpp"
#include <regex>
#include <string>
#include <algorithm>
#include <cctype>
#include <sstream>

std::vector<Diagnostic> CheckpatchLinter::run(const std::filesystem::path& project_dir) {
    std::vector<Diagnostic> diagnostics;

    std::ostringstream cmd;
    cmd << "bash '" << project_dir.string() << "/cs/cs.sh' '" << project_dir.string() << "'";

    auto res = run_process(cmd.str());

    static const std::regex rx{R"(^(.+):(\d+):\s*(ERROR|WARNING|CHECK):(\w+):?\s+(.+)$)"};
    std::filesystem::path canonical_proj;
    std::error_code ec_canon;
    canonical_proj = std::filesystem::weakly_canonical(project_dir, ec_canon);

    std::istringstream stream{res.stdout_output};
    std::string line;

    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        std::smatch match;
        if (!std::regex_match(line, match, rx))
            continue;

        Diagnostic diag;
        std::filesystem::path fp = match[1].str();
        std::error_code ec;
        auto rel = std::filesystem::relative(fp, project_dir, ec);
        if (!ec && !rel.empty() && !rel.string().starts_with("..")) {
            diag.file_path = rel.string();
        } else {
            auto rel2 = std::filesystem::relative(std::filesystem::weakly_canonical(fp, ec), canonical_proj, ec);
            if (!ec && !rel2.empty() && !rel2.string().starts_with("..")) {
                diag.file_path = rel2.string();
            } else {
                diag.file_path = fp.filename().string();
            }
        }

        diag.line = std::stoull(match[2].str());

        std::string sev = match[3].str();
        std::transform(sev.begin(), sev.end(), sev.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        diag.severity = std::move(sev);

        diag.rule_id = match[4].str();
        diag.message = match[5].str();

        diagnostics.push_back(std::move(diag));
    }

    return diagnostics;
}
