#include "ethiopic/engine.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <nlohmann/json.hpp>

using namespace ethiopic;
using Json = nlohmann::json;

void require(bool condition, const std::string& description) {
    if (!condition) throw std::runtime_error(description);
}
template<class Function> void must_throw(Function function) {
    bool threw = false;
    try { function(); } catch (const std::exception&) { threw = true; }
    require(threw, "Expected rejection of invalid input");
}
Json optional_message(const std::optional<std::string>& value) {
    return value ? Json(*value) : Json(nullptr);
}
Json state_json(const State& state) {
    Json kind = nullptr;
    if (state.kind == CompositionKind::letter) kind = "letter";
    if (state.kind == CompositionKind::punctuation) kind = "punct";
    if (state.kind == CompositionKind::numeral) kind = "numeral";
    return {{"caps", state.caps}, {"layerLabel", state.layer_label}, {"kind", kind},
        {"raw", to_utf8(state.raw)}, {"composition", to_utf8(state.composition)},
        {"message", optional_message(state.message)}};
}
Json result_json(const Result& result) {
    return {{"commit", to_utf8(result.commit)}, {"composition", to_utf8(result.composition)},
        {"handled", result.handled}, {"message", optional_message(result.message)}};
}
std::vector<Text> parse_keys(const Text& input) {
    const std::vector<Text> controls = {U"[Caps]", U"[BS]", U"[Enter]", U"[Left]",
        U"[Right]", U"[Home]", U"[End]", U"[Delete]"};
    std::vector<Text> tokens;
    for (std::size_t index = 0; index < input.size();) {
        const auto control = std::find_if(controls.begin(), controls.end(), [&](const Text& value) {
            return input.compare(index, value.size(), value) == 0;
        });
        if (control != controls.end()) {
            tokens.push_back(*control);
            index += control->size();
        } else {
            tokens.emplace_back(1, input[index++]);
        }
    }
    return tokens;
}

// This host model owns committed text and the caret. The engine owns only composition.
struct Host {
    Engine engine;
    Text document;
    std::size_t cursor = 0;
    Result last;
    explicit Host(std::shared_ptr<const Tables> tables) : engine(std::move(tables)) {}
    void insert(const Text& value) {
        document.insert(cursor, value);
        cursor += value.size();
    }
    void boundary() {
        last = engine.boundary();
        insert(last.commit);
    }
    void step(const Text& token) {
        if (token == U"[Caps]") {
            last = engine.set_caps(!engine.state().caps);
            insert(last.commit);
        } else if (token == U"[BS]") {
            last = engine.backspace();
            insert(last.commit);
            if (!last.handled && cursor > 0) document.erase(--cursor, 1);
        } else if (token == U"[Enter]") {
            boundary();
            insert(U"\n");
        } else if (token == U"[Left]") {
            boundary();
            if (cursor > 0) --cursor;
        } else if (token == U"[Right]") {
            boundary();
            if (cursor < document.size()) ++cursor;
        } else if (token == U"[Home]") {
            boundary();
            while (cursor > 0 && document[cursor - 1] != U'\n') --cursor;
        } else if (token == U"[End]") {
            boundary();
            while (cursor < document.size() && document[cursor] != U'\n') ++cursor;
        } else if (token == U"[Delete]") {
            boundary();
            if (cursor < document.size()) document.erase(cursor, 1);
        } else {
            require(token.size() == 1, "Expected one input character");
            const auto context = cursor > 0 ? std::optional<char32_t>(document[cursor - 1]) : std::nullopt;
            last = engine.key_char(token.front(), context);
            insert(last.commit);
            if (!last.handled) insert(token);
        }
    }
    Text text() const {
        return document.substr(0, cursor) + engine.state().composition + document.substr(cursor);
    }
    Json snapshot() const {
        return {{"text", to_utf8(text())}, {"committed", to_utf8(document)}, {"cursor", cursor},
            {"state", state_json(engine.state())}, {"result", result_json(last)}};
    }
};

int main(int argc, char** argv) {
    try {
        if (argc != 3) throw std::invalid_argument("Usage: ethiopic_tests SPEC_JSON GOLDEN_JSON|--trace");
        const auto tables = load_spec(std::filesystem::path(from_utf8(argv[1])));
        if (std::string_view(argv[2]) == "--trace") {
            std::string line;
            while (std::getline(std::cin, line)) {
                const auto tokens = Json::parse(line);
                Host host(tables);
                Json snapshots = Json::array();
                for (const auto& token : tokens) {
                    host.step(from_utf8(token.get<std::string>()));
                    snapshots.push_back(host.snapshot());
                }
                std::cout << snapshots.dump() << '\n';
            }
            return 0;
        }
        std::ifstream stream(std::filesystem::path(from_utf8(argv[2])));
        require(static_cast<bool>(stream), "Cannot read golden cases");
        const auto golden = Json::parse(stream);
        std::size_t checks = 0;
        for (const auto& entry : golden) {
            Host host(tables);
            for (const auto& token : parse_keys(from_utf8(entry.at("keys").get<std::string>()))) host.step(token);
            require(host.text() == from_utf8(entry.at("expected").get<std::string>()),
                "Golden case failed: " + entry.at("keys").get<std::string>() + " got " + to_utf8(host.text()));
            ++checks;
        }
        for (const auto caps : {false, true}) {
            const auto& map = caps ? tables->caps : tables->core;
            for (const auto& [sequence, expected] : map) {
                Engine engine(tables);
                engine.set_caps(caps);
                for (const auto key : sequence) engine.key_char(key);
                require(engine.state().composition == expected, "Mapping failed");
                const auto removed = engine.backspace();
                require(removed.commit.empty() && removed.composition.empty() &&
                    engine.state().raw.empty() && engine.state().kind == CompositionKind::none,
                    "Character Backspace failed");
                ++checks;
            }
        }
        for (const auto& [sequence, expected] : tables->punctuation) {
            Engine engine(tables);
            for (const auto key : sequence) engine.key_char(key);
            require(engine.state().composition == expected, "Punctuation failed");
            auto remainder = expected;
            remainder.pop_back();
            require(engine.backspace().commit == remainder, "Punctuation Backspace failed");
            ++checks;
        }
        Engine engine(tables);
        engine.key_char(U'\x60');
        for (int index = 0; index < 32; ++index) engine.key_char(U'9');
        const auto before = engine.state().composition;
        require(engine.key_char(U'1').message.has_value(), "Missing numeral limit feedback");
        require(engine.state().raw.size() == 32 && engine.state().composition == before, "Overflow changed buffer");
        require(!engine.backspace().message && engine.state().kind == CompositionKind::none, "Deletion failed to clear limit");
        require(!engine.key_char(U'1').handled, "Deleted numeral resumed raw input");
        require(to_ethiopic_numeral("9007199254740992", *tables) !=
            to_ethiopic_numeral("9007199254740993", *tables), "Numeral precision loss");
        require(to_ethiopic_numeral("100000000", *tables) == from_utf8("፼፼"), "Myriad grouping failed");
        require(to_ethiopic_numeral(std::string(32, '0'), *tables) == U"0", "Zero buffer failed");
        must_throw([&] { to_ethiopic_numeral(std::string(33, '1'), *tables); });
        must_throw([&] { to_ethiopic_numeral("12x", *tables); });
        must_throw([&] { Engine invalid(nullptr); });
        const auto unicode = from_utf8("አ😀\n");
        require(to_utf8(unicode) == "አ😀\n", "Unicode round trip failed");
        for (const std::string& invalid : {std::string("\xc0\xaf"), std::string("\xed\xa0\x80"),
            std::string("\xf4\x90\x80\x80"), std::string("\xe1\x88"), std::string("\xe1\x20\x80")}) {
            must_throw([&] { from_utf8(invalid); });
        }
        engine.key_char(U'b');
        const auto saved = engine.state().composition;
        must_throw([&] { engine.key_char(0xd800); });
        require(engine.state().composition == saved, "Invalid input changed state");
        Engine independent(tables);
        independent.set_caps(true);
        independent.key_char(U's');
        require(engine.state().composition == saved && independent.state().composition == from_utf8("ሥ"),
            "Instances share mutable composition");
        std::cout << golden.size() << " golden cases and " << checks - golden.size()
            << " mapping/deletion checks passed; Unicode, precision, limits, and isolation passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
