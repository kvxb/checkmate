#include "fixers/c_fixers.hpp"
#include "core/fixer.hpp"
#include "util/tree_sitter.hpp"
#include <tree_sitter/api.h>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <memory>
#include <cctype>

// Helper to find byte offsets for a line
static std::pair<uint32_t, uint32_t> line_byte_range(std::string_view source, uint32_t line_0based) {
    uint32_t start = 0;
    uint32_t current_line = 0;
    while (current_line < line_0based && start < source.size()) {
        if (source[start] == '\n') ++current_line;
        ++start;
    }
    uint32_t end = start;
    while (end < source.size() && source[end] != '\n') ++end;
    return {start, end};
}

class SpacingFixer : public Fixer {
public:
    std::string rule_id() const override { return "SPACING"; }
    
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        std::vector<TextEdit> edits;
        if (diag.line == 0) return edits;
        uint32_t row = diag.line - 1;
        auto [start, end] = line_byte_range(source, row);
        std::string_view line = source.substr(start, end - start);
        
        if (diag.message.find("spaces required around") != std::string::npos ||
            diag.message.find("spaces preferred around") != std::string::npos) {
            
            char op = 0;
            if (size_t pos = diag.message.find("that '"); pos != std::string::npos) {
                op = diag.message[pos + 6];
            } else if (size_t pos = diag.message.find("that "); pos != std::string::npos) {
                op = diag.message[pos + 5]; // generic
            }
            if (op != 0) {
                size_t p = line.find(op);
                if (p != std::string_view::npos) {
                    // Check if need space before
                    if (p > 0 && !std::isspace(line[p - 1])) {
                        edits.push_back({start + (uint32_t)p, start + (uint32_t)p, " "});
                    }
                    // Check if need space after
                    if (p + 1 < line.size() && !std::isspace(line[p + 1])) {
                        edits.push_back({start + (uint32_t)p + 1, start + (uint32_t)p + 1, " "});
                    }
                }
            }
        } else if (diag.message.find("space prohibited after") != std::string::npos) {
            char op = 0;
            if (size_t pos = diag.message.find("parenthesis '"); pos != std::string::npos) {
                op = diag.message[pos + 13];
            } else if (size_t pos = diag.message.find("that '"); pos != std::string::npos) {
                op = diag.message[pos + 6];
            }
            if (op != 0) {
                size_t p = line.find(op);
                if (p != std::string_view::npos) {
                    size_t space_end = p + 1;
                    while (space_end < line.size() && std::isspace(line[space_end])) {
                        space_end++;
                    }
                    if (space_end > p + 1) {
                        edits.push_back({start + (uint32_t)p + 1, start + (uint32_t)space_end, ""});
                    }
                }
            }
        } else if (diag.message.find("space prohibited before") != std::string::npos) {
            char op = 0;
            if (diag.message.find("semicolon") != std::string::npos) {
                op = ';';
            } else if (size_t pos = diag.message.find("parenthesis '"); pos != std::string::npos) {
                op = diag.message[pos + 13];
            } else if (size_t pos = diag.message.find("that '"); pos != std::string::npos) {
                op = diag.message[pos + 6];
            }
            if (op != 0) {
                size_t p = line.find(op);
                if (p != std::string_view::npos && p > 0) {
                    size_t space_start = p;
                    while (space_start > 0 && std::isspace(line[space_start - 1])) {
                        space_start--;
                    }
                    if (space_start < p) {
                        edits.push_back({start + (uint32_t)space_start, start + (uint32_t)p, ""});
                    }
                }
            }
        } else if (diag.message.find("space required before") != std::string::npos) {
            char op = 0;
            if (size_t pos = diag.message.find("parenthesis '"); pos != std::string::npos) {
                op = diag.message[pos + 13];
            }
            if (op != 0) {
                size_t p = line.find(op);
                if (p != std::string_view::npos && p > 0 && !std::isspace(line[p - 1])) {
                    edits.push_back({start + (uint32_t)p, start + (uint32_t)p, " "});
                }
            }
        } else if (diag.message.find("space required after") != std::string::npos) {
            char op = 0;
            if (size_t pos = diag.message.find("that '"); pos != std::string::npos) {
                op = diag.message[pos + 6];
            }
            if (op != 0) {
                size_t p = line.find(op);
                if (p != std::string_view::npos && p + 1 < line.size() && !std::isspace(line[p + 1])) {
                    edits.push_back({start + (uint32_t)p + 1, start + (uint32_t)p + 1, " "});
                }
            }
        }
        
        return edits;
    }
};

class OpenBraceFixer : public Fixer {
public:
    std::string rule_id() const override { return "OPEN_BRACE"; }
    
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        std::vector<TextEdit> edits;
        if (diag.line == 0) return edits;
        uint32_t row = diag.line - 1;
        
        if (diag.message.find("following function definitions go on the next line") != std::string::npos) {
            auto [start, end] = line_byte_range(source, row);
            std::string_view line = source.substr(start, end - start);
            size_t p = line.rfind('{');
            if (p != std::string_view::npos && p > 0) {
                size_t ws_start = p;
                while (ws_start > 0 && std::isspace(line[ws_start - 1])) {
                    ws_start--;
                }
                edits.push_back({start + (uint32_t)ws_start, start + (uint32_t)p, "\n"});
            }
        } else if (diag.message.find("should be on the previous line") != std::string::npos) {
            auto [start, end] = line_byte_range(source, row);
            std::string_view line = source.substr(start, end - start);
            size_t p = line.find('{');
            if (p != std::string_view::npos) {
                if (row > 0) {
                    auto [prev_start, prev_end] = line_byte_range(source, row - 1);
                    uint32_t space_to_remove_start = prev_end;
                    while (space_to_remove_start > prev_start && std::isspace(source[space_to_remove_start - 1])) {
                        space_to_remove_start--;
                    }
                    edits.push_back({space_to_remove_start, start + (uint32_t)p + 1, " {"});
                }
            } else {
                // The brace is on the next line (row + 1)
                auto [next_start, next_end] = line_byte_range(source, row + 1);
                if (next_start < source.size()) {
                    std::string_view next_line = source.substr(next_start, next_end - next_start);
                    size_t np = next_line.find('{');
                    if (np != std::string_view::npos) {
                        uint32_t curr_end = end;
                        while (curr_end > start && std::isspace(source[curr_end - 1])) {
                            curr_end--;
                        }
                        edits.push_back({curr_end, next_start + (uint32_t)np + 1, " {"});
                    }
                }
            }
        }
        
        return edits;
    }
};

class LeadingSpaceFixer : public Fixer {
public:
    std::string rule_id() const override { return "LEADING_SPACE"; }
    
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        std::vector<TextEdit> edits;
        if (diag.line == 0) return edits;
        uint32_t row = diag.line - 1;
        auto [start, end] = line_byte_range(source, row);
        std::string_view line = source.substr(start, end - start);
        
        size_t spaces = 0;
        while (spaces < line.size() && line[spaces] == ' ') {
            spaces++;
        }
        if (spaces > 0) {
            std::string replacement((spaces / 4), '\t');
            if (spaces % 4 != 0) {
                replacement += std::string(spaces % 4, ' ');
            }
            edits.push_back({start, start + (uint32_t)spaces, replacement});
        }
        
        return edits;
    }
};

class TrailingWhitespaceFixer : public Fixer {
public:
    std::string rule_id() const override { return "TRAILING_WHITESPACE"; }
    
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        std::vector<TextEdit> edits;
        if (diag.line == 0) return edits;
        uint32_t row = diag.line - 1;
        auto [start, end] = line_byte_range(source, row);
        std::string_view line = source.substr(start, end - start);
        
        size_t ws_start = line.size();
        while (ws_start > 0 && std::isspace(line[ws_start - 1])) {
            ws_start--;
        }
        if (ws_start < line.size()) {
            edits.push_back({start + (uint32_t)ws_start, end, ""});
        }
        
        return edits;
    }
};

class CodeIndentFixer : public Fixer {
public:
    std::string rule_id() const override { return "CODE_INDENT"; }
    
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        std::vector<TextEdit> edits;
        if (diag.line == 0) return edits;
        uint32_t row = diag.line - 1;
        auto [start, end] = line_byte_range(source, row);
        std::string_view line = source.substr(start, end - start);
        
        size_t spaces = 0;
        while (spaces < line.size() && line[spaces] == ' ') {
            spaces++;
        }
        if (spaces > 0) {
            std::string replacement((spaces / 8), '\t');
            if (spaces % 8 != 0) {
                replacement += std::string(spaces % 8, ' ');
            }
            edits.push_back({start, start + (uint32_t)spaces, replacement});
        }
        
        return edits;
    }
};

class FunctionWithoutArgsFixer : public Fixer {
public:
    std::string rule_id() const override { return "FUNCTION_WITHOUT_ARGS"; }
    
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        std::vector<TextEdit> edits;
        if (diag.line == 0) return edits;
        uint32_t row = diag.line - 1;
        auto [start, end] = line_byte_range(source, row);
        std::string_view line = source.substr(start, end - start);
        
        size_t open_p = line.find('(');
        if (open_p != std::string_view::npos) {
            size_t close_p = line.find(')', open_p);
            if (close_p != std::string_view::npos) {
                bool only_ws = true;
                for (size_t i = open_p + 1; i < close_p; ++i) {
                    if (!std::isspace(static_cast<unsigned char>(line[i]))) {
                        only_ws = false;
                        break;
                    }
                }
                if (only_ws) {
                    edits.push_back({start + (uint32_t)open_p, start + (uint32_t)close_p + 1, "(void)"});
                }
            }
        }
        
        return edits;
    }
};

class LongLineStringFixer : public Fixer {
public:
    std::string rule_id() const override { return "LONG_LINE_STRING"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        return {};
    }
};


void register_c_fixers(FixerRegistry& registry) {
    registry.register_fixer(std::make_unique<SpacingFixer>());
    registry.register_fixer(std::make_unique<OpenBraceFixer>());
    registry.register_fixer(std::make_unique<LeadingSpaceFixer>());
    registry.register_fixer(std::make_unique<TrailingWhitespaceFixer>());
    registry.register_fixer(std::make_unique<CodeIndentFixer>());
    registry.register_fixer(std::make_unique<FunctionWithoutArgsFixer>());
    registry.register_fixer(std::make_unique<LongLineStringFixer>());
}
