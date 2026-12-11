#pragma once
#include "common.hpp"
#include <array>

namespace ahh {
enum class KeyKind { character, backspace, boundary, shift };
struct KeyInput { KeyKind kind = KeyKind::boundary; char32_t character = 0; bool caps = false; };
inline bool needs_literal_case(const KeyInput& input) {
    return input.caps && input.kind == KeyKind::character &&
        ((input.character >= U'a' && input.character <= U'z') || (input.character >= U'A' && input.character <= U'Z'));
}

// US virtual-key layout. Caps selects the Ethiopic layer; only Shift changes case.
inline KeyInput translate_key(UINT key, const std::array<BYTE,256>& state) {
    const auto down = [&](UINT value) { return (state[value] & 0x80) != 0; };
    KeyInput input;
    input.caps = (state[VK_CAPITAL] & 1) != 0;
    if (down(VK_CONTROL) || down(VK_MENU) || down(VK_LWIN) || down(VK_RWIN) ||
        key == VK_CONTROL || key == VK_LCONTROL || key == VK_RCONTROL ||
        key == VK_MENU || key == VK_LMENU || key == VK_RMENU || key == VK_LWIN || key == VK_RWIN) return input;
    if (key == VK_SHIFT || key == VK_LSHIFT || key == VK_RSHIFT) { input.kind = KeyKind::shift; return input; }
    if (key == VK_BACK) { input.kind = KeyKind::backspace; return input; }
    const bool shift = down(VK_SHIFT) || down(VK_LSHIFT) || down(VK_RSHIFT);
    if (key >= 'A' && key <= 'Z') input.character = key - 'A' + (shift ? U'A' : U'a');
    else if (key >= '0' && key <= '9') input.character = shift ? U")!@#$%^&*("[key - '0'] : key;
    else if (key >= VK_NUMPAD0 && key <= VK_NUMPAD9) input.character = U'0' + key - VK_NUMPAD0;
    else switch (key) {
        case VK_OEM_1: input.character = shift ? U':' : U';'; break;
        case VK_OEM_PLUS: input.character = shift ? U'+' : U'='; break;
        case VK_OEM_COMMA: input.character = shift ? U'<' : U','; break;
        case VK_OEM_MINUS: input.character = shift ? U'_' : U'-'; break;
        case VK_OEM_PERIOD: input.character = shift ? U'>' : U'.'; break;
        case VK_OEM_2: input.character = shift ? U'?' : U'/'; break;
        case VK_OEM_3: input.character = shift ? U'~' : U'`'; break;
        case VK_OEM_4: input.character = shift ? U'{' : U'['; break;
        case VK_OEM_5: input.character = shift ? U'|' : U'\\'; break;
        case VK_OEM_6: input.character = shift ? U'}' : U']'; break;
        case VK_OEM_7: input.character = shift ? U'"' : U'\''; break;
        case VK_DECIMAL: input.character = U'.'; break;
        case VK_ADD: input.character = U'+'; break;
        case VK_SUBTRACT: input.character = U'-'; break;
        case VK_MULTIPLY: input.character = U'*'; break;
        case VK_DIVIDE: input.character = U'/'; break;
    }
    if (input.character) input.kind = KeyKind::character;
    return input;
}
inline KeyInput current_key(WPARAM key) {
    std::array<BYTE,256> state{};
    GetKeyboardState(state.data());
    return translate_key(static_cast<UINT>(key), state);
}
}
