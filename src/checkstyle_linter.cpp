#include "linters/checkstyle_linter.hpp"
#include "util/process.hpp"
#include <string_view>
#include <charconv>
#include <sstream>
#include <cstring>

static std::string_view extract_xml_attr(std::string_view tag, std::string_view attr) {
    std::string needle{attr};
    needle += "=\"";
    auto p = tag.find(needle);
    if (p == std::string_view::npos) return {};
    p += needle.length();
    auto e = tag.find('"', p);
    if (e == std::string_view::npos) return {};
    return tag.substr(p, e - p);
}

static std::string decode_xml_entities(std::string_view sv) {
    std::string s{sv};
    auto replace_all = [&](const char* from, const char* to) {
        size_t flen = std::strlen(from);
        size_t pos = 0;
        while ((pos = s.find(from, pos)) != std::string::npos) {
            s.replace(pos, flen, to);
            pos += std::strlen(to);
        }
    };
    replace_all("&apos;", "'");
    replace_all("&lt;", "<");
    replace_all("&gt;", ">");
    replace_all("&amp;", "&");
    replace_all("&quot;", "\"");
    return s;
}

std::vector<Diagnostic> CheckstyleLinter::run(const std::filesystem::path& project_dir) {
    std::vector<Diagnostic> diagnostics;

    std::ostringstream cmd;
    cmd << "java -jar '" << jar_path_.string()
        << "' -c '" << config_path_.string()
        << "' -f xml '" << project_dir.string() << "/src/main'";

    auto res = run_process(cmd.str());

    std::string_view out = res.stdout_output;
    std::string current_file;
    std::error_code ec_canon;
    std::filesystem::path canon_proj = std::filesystem::weakly_canonical(project_dir, ec_canon);

    size_t pos = 0;
    while ((pos = out.find('<', pos)) != std::string_view::npos) {
        size_t end_pos = out.find('>', pos);
        if (end_pos == std::string_view::npos) break;

        std::string_view tag = out.substr(pos + 1, end_pos - pos - 1);

        if (tag.starts_with("file ")) {
            auto name = extract_xml_attr(tag, "name");
            std::filesystem::path fp{name};
            std::error_code ec;
            auto rel = std::filesystem::relative(fp, canon_proj, ec);
            if (!ec && !rel.empty() && !rel.string().starts_with("..")) {
                current_file = rel.string();
            } else {
                current_file = std::string{name};
            }
        } else if (tag.starts_with("error ")) {
            Diagnostic diag;
            diag.file_path = current_file;

            auto line_str = extract_xml_attr(tag, "line");
            if (!line_str.empty())
                std::from_chars(line_str.data(), line_str.data() + line_str.size(), diag.line);

            auto col_str = extract_xml_attr(tag, "column");
            if (!col_str.empty()) {
                size_t col = 0;
                std::from_chars(col_str.data(), col_str.data() + col_str.size(), col);
                diag.column = col;
            }

            diag.severity = std::string{extract_xml_attr(tag, "severity")};
            diag.message = decode_xml_entities(extract_xml_attr(tag, "message"));

            auto source = extract_xml_attr(tag, "source");
            auto last_dot = source.find_last_of('.');
            if (last_dot != std::string_view::npos)
                source = source.substr(last_dot + 1);
            if (source.ends_with("Check"))
                source.remove_suffix(5);
            diag.rule_id = std::string{source};

            diagnostics.push_back(std::move(diag));
        }
        pos = end_pos + 1;
    }

    return diagnostics;
}
