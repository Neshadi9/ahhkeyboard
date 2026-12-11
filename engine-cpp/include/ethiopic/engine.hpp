#pragma once
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>

namespace ethiopic {
using Text = std::u32string;
using Mapping = std::map<Text, Text>;
Text from_utf8(std::string_view input);
std::string to_utf8(std::u32string_view input);

struct Tables {
    Mapping core, caps, punctuation;
    std::set<char32_t> punctuation_starts, digit_context_keys;
    std::map<unsigned, Text> numeral_glyphs;
    std::size_t max_raw_digits = 32;
    char32_t numeral_prefix = U'\x60';
    char32_t syllable_breaker = U'\'';
    Text empty_numeral_display;
    std::string length_limit_message, core_label, caps_label;
};
std::shared_ptr<const Tables> load_spec(const std::filesystem::path& path);
std::shared_ptr<const Tables> parse_spec(std::string_view json);
Text to_ethiopic_numeral(std::string_view digits, const Tables& tables);
enum class CompositionKind { none, letter, punctuation, numeral };
struct Result {
    Text commit, composition;
    bool handled = false;
    std::optional<std::string> message;
};
struct State {
    bool caps = false;
    std::string layer_label;
    CompositionKind kind = CompositionKind::none;
    Text raw, composition;
    std::optional<std::string> message;
};
class Engine {
public:
    explicit Engine(std::shared_ptr<const Tables> tables);
    Result key_char(char32_t character, std::optional<char32_t> preceding = std::nullopt);
    Result backspace();
    Result boundary();
    Result set_caps(bool enabled);
    State state() const;
private:
    const Mapping& letter_map() const;
    Text display() const;
    Result result(Text commit, bool handled) const;
    void clear_composition();
    void commit_active(Text& output, std::optional<char32_t>& context);
    bool start_character(char32_t character, std::optional<char32_t> context);
    std::shared_ptr<const Tables> tables_;
    bool caps_ = false;
    CompositionKind kind_ = CompositionKind::none;
    Text raw_;
    bool digit_context_ = false;
    std::optional<std::string> message_;
};
} // namespace ethiopic
