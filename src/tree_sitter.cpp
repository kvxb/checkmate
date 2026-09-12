#include "util/tree_sitter.hpp"

UniqueParser make_parser(const TSLanguage* lang) {
    TSParser* parser = ts_parser_new();
    ts_parser_set_language(parser, lang);
    return UniqueParser(parser);
}

UniqueTree parse_source(TSParser* parser, std::string_view source) {
    TSTree* tree = ts_parser_parse_string(parser, nullptr, source.data(), source.length());
    return UniqueTree(tree);
}

TSNode node_at(TSNode root, uint32_t row, uint32_t col) {
    TSPoint point = {row, col};
    return ts_node_descendant_for_point_range(root, point, point);
}

std::string_view node_text(TSNode node, std::string_view source) {
    if (ts_node_is_null(node)) {
        return {};
    }
    uint32_t start = ts_node_start_byte(node);
    uint32_t end = ts_node_end_byte(node);
    if (start <= end && end <= source.length()) {
        return source.substr(start, end - start);
    }
    return {};
}

TSNode node_child_by_field(TSNode node, const char* field) {
    return ts_node_child_by_field_name(node, field, std::string_view(field).length());
}
