#include "ethiopic/engine.hpp"
#include <stdexcept>

namespace ethiopic {
Text from_utf8(std::string_view input) {
    Text output;
    for (std::size_t index = 0; index < input.size();) {
        const auto first = static_cast<unsigned char>(input[index++]);
        char32_t codepoint = first;
        unsigned count = 0;
        char32_t minimum = 0;
        if (first >= 0xc2 && first <= 0xdf) {
            codepoint = first & 0x1f; count = 1; minimum = 0x80;
        } else if (first >= 0xe0 && first <= 0xef) {
            codepoint = first & 0x0f; count = 2; minimum = 0x800;
        } else if (first >= 0xf0 && first <= 0xf4) {
            codepoint = first & 0x07; count = 3; minimum = 0x10000;
        } else if (first >= 0x80) {
            throw std::invalid_argument("Invalid UTF-8 leading byte");
        }
        if (index + count > input.size()) throw std::invalid_argument("Truncated UTF-8");
        for (unsigned part = 0; part < count; ++part) {
            const auto byte = static_cast<unsigned char>(input[index++]);
            if ((byte & 0xc0) != 0x80) throw std::invalid_argument("Invalid UTF-8 continuation");
            codepoint = (codepoint << 6) | (byte & 0x3f);
        }
        if (codepoint < minimum || codepoint > 0x10ffff ||
            (codepoint >= 0xd800 && codepoint <= 0xdfff)) {
            throw std::invalid_argument("Invalid Unicode scalar value");
        }
        output.push_back(codepoint);
    }
    return output;
}
std::string to_utf8(std::u32string_view input) {
    std::string output;
    for (const auto codepoint : input) {
        if (codepoint > 0x10ffff || (codepoint >= 0xd800 && codepoint <= 0xdfff)) {
            throw std::invalid_argument("Invalid Unicode scalar value");
        }
        if (codepoint < 0x80) {
            output.push_back(static_cast<char>(codepoint));
        } else if (codepoint < 0x800) {
            output.push_back(static_cast<char>(0xc0 | (codepoint >> 6)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        } else if (codepoint < 0x10000) {
            output.push_back(static_cast<char>(0xe0 | (codepoint >> 12)));
            output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        } else {
            output.push_back(static_cast<char>(0xf0 | (codepoint >> 18)));
            output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f)));
            output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        }
    }
    return output;
}
} // namespace ethiopic
