#include "fixers/java_fixers.hpp"
#include "util/tree_sitter.hpp"
#include "core/diagnostic.hpp"
#include "core/text_edit.hpp"
#include <tree_sitter/api.h>
#include <string_view>
#include <string>
#include <vector>
#include <memory>
#include <algorithm>


namespace {

std::pair<uint32_t, uint32_t> get_pos(const Diagnostic& diag) {
    return {
        static_cast<uint32_t>(diag.line > 0 ? diag.line - 1 : 0),
        static_cast<uint32_t>(diag.column.value_or(1) > 0 ? diag.column.value_or(1) - 1 : 0)
    };
}

std::pair<size_t, size_t> get_line_range(std::string_view source, size_t line_idx) {
    size_t current = 0;
    size_t start = 0;
    for (size_t i = 0; i < source.size(); ++i) {
        if (current == line_idx) {
            size_t end = i;
            while (end < source.size() && source[end] != '\n') end++;
            return {start, end};
        }
        if (source[i] == '\n') {
            current++;
            start = i + 1;
        }
    }
    return {start, source.size()};
}

std::vector<TextEdit> remove_whitespace_before(uint32_t start_byte, std::string_view source) {
    uint32_t end = start_byte;
    uint32_t start = end;
    while (start > 0 && (source[start - 1] == ' ' || source[start - 1] == '\t')) {
        start--;
    }
    if (start < end) {
        return {{start, end, ""}};
    }
    return {};
}

std::vector<TextEdit> remove_whitespace_after(uint32_t end_byte, std::string_view source) {
    uint32_t start = end_byte;
    uint32_t end = start;
    while (end < source.size() && (source[end] == ' ' || source[end] == '\t')) {
        end++;
    }
    if (start < end) {
        return {{start, end, ""}};
    }
    return {};
}

class WhitespaceAroundFixer : public Fixer {
public:
    std::string rule_id() const override { return "WhitespaceAround"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        if (diag.message.find("not preceded") != std::string::npos) {
            return {{ts_node_start_byte(node), ts_node_start_byte(node), " "}};
        } else if (diag.message.find("not followed") != std::string::npos) {
            return {{ts_node_end_byte(node), ts_node_end_byte(node), " "}};
        }
        return {};
    }
};

class WhitespaceAfterFixer : public Fixer {
public:
    std::string rule_id() const override { return "WhitespaceAfter"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        uint32_t pos = ts_node_end_byte(node);
        if (pos < source.size() && source[pos] != ' ' && source[pos] != '\n' && source[pos] != '\t') {
            return {{pos, pos, " "}};
        }
        return {};
    }
};

class NoWhitespaceBeforeFixer : public Fixer {
public:
    std::string rule_id() const override { return "NoWhitespaceBefore"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        return remove_whitespace_before(ts_node_start_byte(node), source);
    }
};

class NoWhitespaceAfterFixer : public Fixer {
public:
    std::string rule_id() const override { return "NoWhitespaceAfter"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        return remove_whitespace_after(ts_node_end_byte(node), source);
    }
};

class ParenPadFixer : public Fixer {
public:
    std::string rule_id() const override { return "ParenPad"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        if (diag.message.find("followed") != std::string::npos || diag.message.find("after '('") != std::string::npos) {
            return remove_whitespace_after(ts_node_end_byte(node), source);
        } else {
            return remove_whitespace_before(ts_node_start_byte(node), source);
        }
    }
};

class FileTabCharacterFixer : public Fixer {
public:
    std::string rule_id() const override { return "FileTabCharacter"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        auto [start, end] = get_line_range(source, row);
        std::vector<TextEdit> edits;
        for (size_t i = start; i < end; ++i) {
            if (source[i] == '\t') {
                edits.push_back({static_cast<uint32_t>(i), static_cast<uint32_t>(i + 1), "    "});
            }
        }
        return edits;
    }
};

class RegexpSinglelineFixer : public Fixer {
public:
    std::string rule_id() const override { return "RegexpSingleline"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        auto [start, end] = get_line_range(source, row);
        size_t curr = end;
        while (curr > start && (source[curr - 1] == ' ' || source[curr - 1] == '\t')) {
            curr--;
        }
        if (curr < end) {
            return {{static_cast<uint32_t>(curr), static_cast<uint32_t>(end), ""}};
        }
        return {};
    }
};

class FinalParametersFixer : public Fixer {
public:
    std::string rule_id() const override { return "FinalParameters"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        TSNode parent = ts_node_parent(node);
        while (!ts_node_is_null(parent) && std::string_view(ts_node_type(parent)) != "formal_parameter") {
            parent = ts_node_parent(parent);
        }
        if (!ts_node_is_null(parent)) {
            TSNode type_node = node_child_by_field(parent, "type");
            if (!ts_node_is_null(type_node)) {
                return {{ts_node_start_byte(type_node), ts_node_start_byte(type_node), "final "}};
            }
        }
        return {};
    }
};

class NeedBracesFixer : public Fixer {
public:
    std::string rule_id() const override { return "NeedBraces"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        
        while (!ts_node_is_null(node)) {
            std::string_view type = ts_node_type(node);
            if (type == "if_statement" || type == "while_statement" || 
                type == "for_statement" || type == "enhanced_for_statement" || 
                type == "do_statement") {
                break;
            }
            node = ts_node_parent(node);
        }
        if (ts_node_is_null(node)) return {};

        TSNode body = node_child_by_field(node, "consequence");
        if (ts_node_is_null(body)) body = node_child_by_field(node, "body");
        if (diag.message.find("'else'") != std::string::npos || ts_node_is_null(body)) {
            TSNode alt = node_child_by_field(node, "alternative");
            if (!ts_node_is_null(alt)) body = alt;
        }

        if (!ts_node_is_null(body) && std::string_view(ts_node_type(body)) != "block") {
            uint32_t start = ts_node_start_byte(body);
            uint32_t end = ts_node_end_byte(body);
            // Indent appropriately
            uint32_t curr = start;
            while (curr > 0 && source[curr - 1] != '\n') curr--;
            uint32_t ws_end = curr;
            while (ws_end < start && (source[ws_end] == ' ' || source[ws_end] == '\t')) ws_end++;
            std::string indent(source.substr(curr, ws_end - curr));

            return {
                {start, end, "{\n" + indent + "    " + std::string(source.substr(start, end - start)) + "\n" + indent + "}"}
            };
        }
        return {};
    }
};

class LeftCurlyFixer : public Fixer {
public:
    std::string rule_id() const override { return "LeftCurly"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        auto [line_start, line_end] = get_line_range(source, row);
        std::string_view line = source.substr(line_start, line_end - line_start);
        size_t p = line.find('{');
        if (p == std::string_view::npos) return {};
        
        bool only_ws_before = true;
        for (size_t i = 0; i < p; ++i) {
            if (line[i] != ' ' && line[i] != '\t') {
                only_ws_before = false;
                break;
            }
        }
        if (only_ws_before && row > 0) {
            auto [prev_start, prev_end] = get_line_range(source, row - 1);
            uint32_t end_prev = static_cast<uint32_t>(prev_end);
            while (end_prev > prev_start && (source[end_prev - 1] == ' ' || source[end_prev - 1] == '\t' || source[end_prev - 1] == '\r')) {
                end_prev--;
            }
            uint32_t brace_byte = static_cast<uint32_t>(line_start + p);
            return {{end_prev, brace_byte + 1, " {"}};
        }
        return {};
    }
};

class UnusedImportsFixer : public Fixer {
public:
    std::string rule_id() const override { return "UnusedImports"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        auto [start, end] = get_line_range(source, row);
        if (end < source.size() && source[end] == '\n') end++;
        return {{static_cast<uint32_t>(start), static_cast<uint32_t>(end), ""}};
    }
};

class RedundantImportFixer : public UnusedImportsFixer {
public:
    std::string rule_id() const override { return "RedundantImport"; }
};

class AvoidStarImportFixer : public UnusedImportsFixer {
public:
    std::string rule_id() const override { return "AvoidStarImport"; }
};

class ArrayTypeStyleFixer : public Fixer {
public:
    std::string rule_id() const override { return "ArrayTypeStyle"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        
        TSNode decl = node;
        while (!ts_node_is_null(decl) && std::string_view(ts_node_type(decl)) != "variable_declarator") {
            decl = ts_node_parent(decl);
        }
        if (!ts_node_is_null(decl)) {
            TSNode array_dims = ts_node_next_sibling(node_child_by_field(decl, "name"));
            if (!ts_node_is_null(array_dims) && std::string_view(ts_node_type(array_dims)) == "dimensions") {
                TSNode parent_decl = ts_node_parent(decl);
                if (!ts_node_is_null(parent_decl)) {
                    TSNode type_node = node_child_by_field(parent_decl, "type");
                    if (!ts_node_is_null(type_node)) {
                        return {
                            {ts_node_start_byte(array_dims), ts_node_end_byte(array_dims), ""},
                            {ts_node_end_byte(type_node), ts_node_end_byte(type_node), "[]"}
                        };
                    }
                }
            }
        }
        return {};
    }
};

class UpperEllFixer : public Fixer {
public:
    std::string rule_id() const override { return "UpperEll"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        uint32_t end = ts_node_end_byte(node);
        if (end > 0 && source[end - 1] == 'l') {
            return {{end - 1, end, "L"}};
        }
        return {};
    }
};

class NewlineAtEndOfFileFixer : public Fixer {
public:
    std::string rule_id() const override { return "NewlineAtEndOfFile"; }
    std::vector<TextEdit> fix(const Diagnostic&, TSNode, std::string_view source) override {
        if (!source.empty() && source.back() != '\n') {
            uint32_t end = static_cast<uint32_t>(source.size());
            return {{end, end, "\n"}};
        }
        return {};
    }
};

class EmptyStatementFixer : public Fixer {
public:
    std::string rule_id() const override { return "EmptyStatement"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        if (std::string_view(ts_node_type(node)) == ";") {
            uint32_t start = ts_node_start_byte(node);
            uint32_t end = ts_node_end_byte(node);
            while (start > 0 && (source[start - 1] == ' ' || source[start - 1] == '\t')) start--;
            while (end < source.size() && (source[end] == ' ' || source[end] == '\t')) end++;
            if (end < source.size() && source[end] == '\n') end++;
            return {{start, end, ""}};
        }
        return {};
    }
};

class MethodParamPadFixer : public Fixer {
public:
    std::string rule_id() const override { return "MethodParamPad"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        return remove_whitespace_after(ts_node_end_byte(node), source);
    }
};

class GenericWhitespaceFixer : public Fixer {
public:
    std::string rule_id() const override { return "GenericWhitespace"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        if (diag.message.find("not preceded") != std::string::npos) {
            return {{ts_node_start_byte(node), ts_node_start_byte(node), " "}};
        } else if (diag.message.find("not followed") != std::string::npos) {
            return {{ts_node_end_byte(node), ts_node_end_byte(node), " "}};
        } else if (diag.message.find("preceded") != std::string::npos) {
            return remove_whitespace_before(ts_node_start_byte(node), source);
        } else if (diag.message.find("followed") != std::string::npos) {
            return remove_whitespace_after(ts_node_end_byte(node), source);
        }
        return {};
    }
};

class MissingJavadocMethodFixer : public Fixer {
public:
    std::string rule_id() const override { return "MissingJavadocMethod"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        while (!ts_node_is_null(node) && std::string_view(ts_node_type(node)) != "method_declaration") {
            node = ts_node_parent(node);
        }
        if (!ts_node_is_null(node)) {
            uint32_t start = ts_node_start_byte(node);
            uint32_t curr = start;
            while (curr > 0 && (source[curr - 1] == ' ' || source[curr - 1] == '\t')) curr--;
            std::string indent(source.substr(curr, start - curr));
            return {{start, start, "/** */\n" + indent}};
        }
        return {};
    }
};

class ModifierOrderFixer : public Fixer {
public:
    std::string rule_id() const override { return "ModifierOrder"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        while (!ts_node_is_null(node) && std::string_view(ts_node_type(node)) != "modifiers") {
            node = ts_node_parent(node);
        }
        if (!ts_node_is_null(node)) {
            std::vector<std::string> order = {
                "public", "protected", "private", "abstract", "default", "static",
                "sealed", "non-sealed", "final", "transient", "volatile", "synchronized",
                "native", "strictfp"
            };
            std::vector<std::pair<std::string, TSNode>> mods;
            uint32_t count = ts_node_child_count(node);
            for (uint32_t i = 0; i < count; ++i) {
                TSNode child = ts_node_child(node, i);
                mods.push_back({std::string(node_text(child, source)), child});
            }
            std::sort(mods.begin(), mods.end(), [&](const auto& a, const auto& b) {
                auto it_a = std::find(order.begin(), order.end(), a.first);
                auto it_b = std::find(order.begin(), order.end(), b.first);
                return it_a < it_b;
            });
            std::string replacement;
            for (size_t i = 0; i < mods.size(); ++i) {
                replacement += mods[i].first;
                if (i + 1 < mods.size()) replacement += " ";
            }
            return {{ts_node_start_byte(node), ts_node_end_byte(node), replacement}};
        }
        return {};
    }
};

class RedundantModifierFixer : public Fixer {
public:
    std::string rule_id() const override { return "RedundantModifier"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        uint32_t start = ts_node_start_byte(node);
        uint32_t end = ts_node_end_byte(node);
        while (end < source.size() && (source[end] == ' ' || source[end] == '\t')) end++;
        return {{start, end, ""}};
    }
};

class TypecastParenPadFixer : public ParenPadFixer {
public:
    std::string rule_id() const override { return "TypecastParenPad"; }
};

class EmptyForIteratorPadFixer : public Fixer {
public:
    std::string rule_id() const override { return "EmptyForIteratorPad"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        return remove_whitespace_before(ts_node_start_byte(node), source);
    }
};

class OperatorWrapFixer : public Fixer {
public:
    std::string rule_id() const override { return "OperatorWrap"; }
    std::vector<TextEdit> fix(const Diagnostic& diag, TSNode root, std::string_view source) override {
        auto [row, col] = get_pos(diag);
        TSNode node = node_at(root, row, col);
        if (ts_node_is_null(node)) return {};
        
        uint32_t start = ts_node_start_byte(node);
        uint32_t end = ts_node_end_byte(node);
        
        uint32_t curr = start;
        while (curr > 0 && source[curr - 1] != '\n') curr--;
        if (curr > 0) {
            uint32_t prev_line_end = curr - 1;
            while (prev_line_end > 0 && (source[prev_line_end - 1] == ' ' || source[prev_line_end - 1] == '\r')) {
                prev_line_end--;
            }
            
            uint32_t op_end = end;
            while (op_end < source.size() && (source[op_end] == ' ' || source[op_end] == '\t')) op_end++;
            
            std::string op_text(source.substr(start, end - start));
            return {
                {start, op_end, ""},
                {prev_line_end, prev_line_end, " " + op_text}
            };
        }
        return {};
    }
};

} // namespace

void register_java_fixers(FixerRegistry& registry) {
    registry.register_fixer(std::make_unique<WhitespaceAroundFixer>());
    registry.register_fixer(std::make_unique<WhitespaceAfterFixer>());
    registry.register_fixer(std::make_unique<NoWhitespaceBeforeFixer>());
    registry.register_fixer(std::make_unique<NoWhitespaceAfterFixer>());
    registry.register_fixer(std::make_unique<ParenPadFixer>());
    registry.register_fixer(std::make_unique<FileTabCharacterFixer>());
    registry.register_fixer(std::make_unique<RegexpSinglelineFixer>());
    registry.register_fixer(std::make_unique<FinalParametersFixer>());
    registry.register_fixer(std::make_unique<NeedBracesFixer>());
    registry.register_fixer(std::make_unique<LeftCurlyFixer>());
    registry.register_fixer(std::make_unique<UnusedImportsFixer>());
    registry.register_fixer(std::make_unique<RedundantImportFixer>());
    registry.register_fixer(std::make_unique<AvoidStarImportFixer>());
    registry.register_fixer(std::make_unique<ArrayTypeStyleFixer>());
    registry.register_fixer(std::make_unique<UpperEllFixer>());
    registry.register_fixer(std::make_unique<NewlineAtEndOfFileFixer>());
    registry.register_fixer(std::make_unique<EmptyStatementFixer>());
    registry.register_fixer(std::make_unique<MethodParamPadFixer>());
    registry.register_fixer(std::make_unique<GenericWhitespaceFixer>());
    registry.register_fixer(std::make_unique<MissingJavadocMethodFixer>());
    registry.register_fixer(std::make_unique<ModifierOrderFixer>());
    registry.register_fixer(std::make_unique<RedundantModifierFixer>());
    registry.register_fixer(std::make_unique<TypecastParenPadFixer>());
    registry.register_fixer(std::make_unique<EmptyForIteratorPadFixer>());
    registry.register_fixer(std::make_unique<OperatorWrapFixer>());
}
