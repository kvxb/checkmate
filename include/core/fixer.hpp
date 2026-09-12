#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <tree_sitter/api.h>
#include "diagnostic.hpp"
#include "text_edit.hpp"

class Fixer {
public:
    virtual ~Fixer() = default;
    virtual std::string rule_id() const = 0;
    virtual std::vector<TextEdit> fix(
        const Diagnostic& diag,
        TSNode root,
        std::string_view source
    ) = 0;
};

class FixerRegistry {
    std::unordered_map<std::string, std::unique_ptr<Fixer>> fixers_;
public:
    void register_fixer(std::unique_ptr<Fixer> f) {
        auto id = f->rule_id();
        fixers_[std::move(id)] = std::move(f);
    }

    Fixer* get(const std::string& rule_id) const {
        auto it = fixers_.find(rule_id);
        return it != fixers_.end() ? it->second.get() : nullptr;
    }

    const auto& all() const { return fixers_; }
};
