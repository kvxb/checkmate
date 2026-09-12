#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <tree_sitter/api.h>

struct ParserDeleter { void operator()(TSParser* p) const { ts_parser_delete(p); } };
struct TreeDeleter   { void operator()(TSTree* t) const   { ts_tree_delete(t); } };

using UniqueParser = std::unique_ptr<TSParser, ParserDeleter>;
using UniqueTree   = std::unique_ptr<TSTree, TreeDeleter>;

UniqueParser make_parser(const TSLanguage* lang);
UniqueTree parse_source(TSParser* parser, std::string_view source);

// Find the most specific node at (row, col), both 0-based
TSNode node_at(TSNode root, uint32_t row, uint32_t col);

// Get the text content of a node from the source
std::string_view node_text(TSNode node, std::string_view source);

// Get the named child by field name
TSNode node_child_by_field(TSNode node, const char* field);
