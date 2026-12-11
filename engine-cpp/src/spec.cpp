#include "ethiopic/engine.hpp"
#include <array>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <nlohmann/json.hpp>

namespace ethiopic {
namespace {
using Json = nlohmann::json;
Text text(const Json& value) { return from_utf8(value.get<std::string>()); }
char32_t character(const Json& value) {
    const auto decoded = text(value);
    if (decoded.size() != 1) throw std::invalid_argument("Expected one Unicode character");
    return decoded.front();
}
void add(Mapping& map, const Text& key, const Text& value) {
    if (key.empty() || value.empty()) throw std::invalid_argument("Empty key or output");
    const auto [position, inserted] = map.emplace(key, value);
    if (!inserted && position->second != value) {
        throw std::invalid_argument("Conflicting mapping for " + to_utf8(key));
    }
}
void add_seven(Mapping& map, const Json& series) {
    constexpr std::array<std::u32string_view, 7> suffixes = {U"e", U"u", U"i", U"a", U"ie", U"", U"o"};
    const auto key = text(series.at("key"));
    const auto& forms = series.at("forms");
    if (forms.size() != suffixes.size()) throw std::invalid_argument("Expected seven orders");
    for (std::size_t index = 0; index < suffixes.size(); ++index) {
        add(map, key + Text(suffixes[index]), Text(1, character(forms.at(index))));
    }
    if (!series.at("hybrid").is_null()) add(map, key + U"ua", Text(1, character(series.at("hybrid"))));
}
void add_five(Mapping& map, const Json& series) {
    constexpr std::array<std::u32string_view, 5> suffixes = {U"e", U"i", U"a", U"ie", U""};
    const auto key = text(series.at("key"));
    const auto& forms = series.at("forms");
    if (forms.size() != suffixes.size()) throw std::invalid_argument("Expected five orders");
    for (std::size_t index = 0; index < suffixes.size(); ++index) {
        add(map, key + Text(suffixes[index]), Text(1, character(forms.at(index))));
    }
    add(map, key + U"u", text(forms.at(4)));
}
void add_vowels(Mapping& map, const Json& vowels) {
    for (const auto group : {"standalone_alf", "standalone_ayn"}) {
        for (const auto& entry : vowels.at(group)) {
            const Text output(1, character(entry.at("char")));
            add(map, text(entry.at("trigger")), output);
            if (entry.contains("alt_triggers")) {
                for (const auto& alternate : entry.at("alt_triggers")) add(map, text(alternate), output);
            }
        }
    }
}
void validate_prefixes(const Mapping& map) {
    for (const auto& [key, value] : map) {
        for (std::size_t length = 1; length < key.size(); ++length) {
            const auto prefix = key.substr(0, length);
            if (!map.contains(prefix)) throw std::invalid_argument("Unmapped prefix " + to_utf8(prefix));
        }
    }
}
} // namespace
std::shared_ptr<const Tables> load_spec(const std::filesystem::path& path) {
    std::ifstream stream(path);
    if (!stream) throw std::runtime_error("Cannot open keymap specification");
    return parse_spec(std::string(std::istreambuf_iterator<char>(stream), {}));
}
std::shared_ptr<const Tables> parse_spec(std::string_view json) {
    const auto spec = Json::parse(json);
    auto tables = std::make_shared<Tables>();
    const auto& rules = spec.at("engine_rules");
    if (rules.at("unrolling_backspace").get<bool>() ||
        rules.at("backspace") != "delete_last_displayed_character_and_commit_remainder") {
        throw std::invalid_argument("Unsupported Backspace policy");
    }
    const auto& layer = spec.at("capslock_layer");
    std::set<char32_t> overridden;
    for (const auto group : {"seven_order_series", "five_order_labialized"}) {
        for (const auto& series : layer.at(group)) {
            const auto key = text(series.at("key"));
            if (key.empty()) throw std::invalid_argument("Empty Caps trigger");
            overridden.insert(key.front());
        }
    }
    for (const auto& series : spec.at("core_consonants")) {
        const auto key = text(series.at("key"));
        if (key.size() != 1) throw std::invalid_argument("Core trigger must be one character");
        add_seven(tables->core, series);
        if (!overridden.contains(key.front())) add_seven(tables->caps, series);
    }
    add_vowels(tables->core, spec.at("vowels"));
    add_vowels(tables->caps, spec.at("vowels"));
    for (const auto& series : layer.at("seven_order_series")) add_seven(tables->caps, series);
    for (const auto& series : layer.at("five_order_labialized")) add_five(tables->caps, series);
    for (const auto& rare : layer.at("rare_ya_forms")) {
        add(tables->caps, text(rare.at("trigger")), Text(1, character(rare.at("char"))));
    }
    for (const auto& [key, value] : spec.at("punctuation_sequences").items()) {
        const auto sequence = from_utf8(key);
        add(tables->punctuation, sequence, text(value));
        tables->punctuation_starts.insert(sequence.front());
    }
    validate_prefixes(tables->core);
    validate_prefixes(tables->caps);
    validate_prefixes(tables->punctuation);
    for (const auto& value : rules.at("punctuation_digit_context").at("applies_to")) {
        tables->digit_context_keys.insert(character(value));
    }
    const auto& numerals = spec.at("numerals");
    const auto limit = numerals.at("max_raw_digits").get<int>();
    if (limit < 1 || limit > 32) throw std::invalid_argument("Numeral limit must be 1 through 32");
    tables->max_raw_digits = static_cast<std::size_t>(limit);
    tables->numeral_prefix = character(numerals.at("prefix"));
    tables->syllable_breaker = character(rules.at("syllable_breaker"));
    tables->empty_numeral_display = text(numerals.at("empty_buffer_display"));
    tables->length_limit_message = numerals.at("length_limit_message").get<std::string>();
    for (const auto& glyph : numerals.at("glyphs")) {
        const auto value = glyph.at("value").get<unsigned>();
        if (!tables->numeral_glyphs.emplace(value, Text(1, character(glyph.at("char")))).second) {
            throw std::invalid_argument("Duplicate numeral glyph value");
        }
    }
    for (unsigned value = 1; value <= 9; ++value) static_cast<void>(tables->numeral_glyphs.at(value));
    for (unsigned value = 10; value <= 100; value += 10) static_cast<void>(tables->numeral_glyphs.at(value));
    static_cast<void>(tables->numeral_glyphs.at(10000));
    const auto& labels = rules.at("caps_layer").at("indicator_labels");
    tables->core_label = labels.at("off").get<std::string>();
    tables->caps_label = labels.at("on").get<std::string>();
    return tables;
}
} // namespace ethiopic
