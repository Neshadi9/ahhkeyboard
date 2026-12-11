#include "ethiopic/engine.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace ethiopic {
namespace {
bool is_digit(char32_t character) { return character >= U'0' && character <= U'9'; }
Text pair(unsigned value, const Tables& tables) {
    Text output;
    const auto tens = value / 10 * 10;
    const auto ones = value % 10;
    if (tens) output += tables.numeral_glyphs.at(tens);
    if (ones) output += tables.numeral_glyphs.at(ones);
    return output;
}
Text chunk(unsigned value, const Tables& tables) {
    Text output;
    const auto hundreds = value / 100;
    if (hundreds) {
        if (hundreds != 1) output += pair(hundreds, tables);
        output += tables.numeral_glyphs.at(100);
    }
    return output + pair(value % 100, tables);
}
// Decimal groups avoid floating-point rounding and 64-bit overflow.
Text numeral(std::string_view digits, const Tables& tables) {
    const auto first = digits.find_first_not_of('0');
    if (first == std::string_view::npos) return {};
    digits.remove_prefix(first);
    if (digits.size() <= 4) {
        unsigned value = 0;
        for (const auto digit : digits) value = value * 10 + static_cast<unsigned>(digit - '0');
        return chunk(value, tables);
    }
    const auto high = digits.substr(0, digits.size() - 4);
    const auto low = digits.substr(digits.size() - 4);
    Text output;
    if (high != "1") output = numeral(high, tables);
    return output + tables.numeral_glyphs.at(10000) + numeral(low, tables);
}
} // namespace
Text to_ethiopic_numeral(std::string_view digits, const Tables& tables) {
    if (digits.size() > tables.max_raw_digits) throw std::invalid_argument("Numeral exceeds input limit");
    if (std::any_of(digits.begin(), digits.end(), [](char digit) { return digit < '0' || digit > '9'; })) {
        throw std::invalid_argument("Numeral input must contain decimal digits");
    }
    const auto output = numeral(digits, tables);
    return output.empty() ? U"0" : output;
}
Engine::Engine(std::shared_ptr<const Tables> tables) : tables_(std::move(tables)) {
    if (!tables_) throw std::invalid_argument("Engine requires a profile");
}
const Mapping& Engine::letter_map() const { return caps_ ? tables_->caps : tables_->core; }
Text Engine::display() const {
    switch (kind_) {
        case CompositionKind::none: return {};
        case CompositionKind::letter: return letter_map().at(raw_);
        case CompositionKind::punctuation:
            if (digit_context_ && raw_.size() == 1 && tables_->digit_context_keys.contains(raw_.front())) return raw_;
            return tables_->punctuation.at(raw_);
        case CompositionKind::numeral:
            return raw_.empty() ? tables_->empty_numeral_display : to_ethiopic_numeral(to_utf8(raw_), *tables_);
    }
    throw std::logic_error("Invalid composition kind");
}
Result Engine::result(Text commit, bool handled) const {
    return {std::move(commit), display(), handled, message_};
}
void Engine::clear_composition() {
    kind_ = CompositionKind::none;
    raw_.clear();
    digit_context_ = false;
    message_.reset();
}
void Engine::commit_active(Text& output, std::optional<char32_t>& context) {
    const auto value = display();
    output += value;
    if (!value.empty()) context = value.back();
    clear_composition();
}
bool Engine::start_character(char32_t character, std::optional<char32_t> context) {
    if (character == tables_->syllable_breaker) return false;
    if (character == tables_->numeral_prefix) {
        kind_ = CompositionKind::numeral;
        raw_.clear();
        return true;
    }
    if (tables_->punctuation_starts.contains(character)) {
        kind_ = CompositionKind::punctuation;
        raw_.assign(1, character);
        digit_context_ = !caps_ && context && is_digit(*context);
        return true;
    }
    const Text key(1, character);
    if (letter_map().contains(key)) {
        kind_ = CompositionKind::letter;
        raw_ = key;
        return true;
    }
    return false;
}
Result Engine::key_char(char32_t character, std::optional<char32_t> preceding) {
    if (character > 0x10ffff || (character >= 0xd800 && character <= 0xdfff)) {
        throw std::invalid_argument("Input must be a Unicode scalar value");
    }
    Text output;
    bool handled = true;
    if (kind_ == CompositionKind::none) {
        handled = start_character(character, preceding);
    } else if (character == tables_->syllable_breaker) {
        commit_active(output, preceding);
    } else if (kind_ == CompositionKind::numeral) {
        if (is_digit(character)) {
            if (raw_.size() >= tables_->max_raw_digits) {
                message_ = tables_->length_limit_message;
            } else {
                raw_.push_back(character);
                message_.reset();
            }
        } else if (character == tables_->numeral_prefix && raw_.empty()) {
            output.push_back(character);
            clear_composition();
        } else {
            commit_active(output, preceding);
            handled = start_character(character, preceding);
        }
    } else {
        const auto candidate = raw_ + character;
        const auto& map = kind_ == CompositionKind::letter ? letter_map() : tables_->punctuation;
        if (map.contains(candidate)) {
            raw_ = candidate;
        } else {
            commit_active(output, preceding);
            handled = start_character(character, preceding);
        }
    }
    return result(std::move(output), handled);
}
Result Engine::backspace() {
    if (kind_ == CompositionKind::none) return result({}, false);
    auto remainder = display();
    if (!remainder.empty()) remainder.pop_back();
    clear_composition();
    return result(std::move(remainder), true);
}
Result Engine::boundary() {
    auto output = display();
    clear_composition();
    return result(std::move(output), false);
}
Result Engine::set_caps(bool enabled) {
    Text output;
    if (caps_ != enabled) {
        output = display();
        clear_composition();
        caps_ = enabled;
    }
    return result(std::move(output), true);
}
State Engine::state() const {
    return {caps_, caps_ ? tables_->caps_label : tables_->core_label, kind_, raw_, display(), message_};
}
} // namespace ethiopic
