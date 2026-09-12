#pragma once

#include <string>
#include <cstdint>

struct TextEdit {
    uint32_t start_byte;
    uint32_t end_byte;  // exclusive
    std::string replacement;

    bool overlaps(const TextEdit& other) const {
        if (start_byte == end_byte && other.start_byte == other.end_byte) {
            return start_byte == other.start_byte;
        }
        if (start_byte == end_byte) {
            return start_byte >= other.start_byte && start_byte < other.end_byte;
        }
        if (other.start_byte == other.end_byte) {
            return other.start_byte >= start_byte && other.start_byte < end_byte;
        }
        return start_byte < other.end_byte && other.start_byte < end_byte;
    }
};
