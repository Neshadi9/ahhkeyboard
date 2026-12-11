#pragma once
#define NOMINMAX
#include <windows.h>
#include <msctf.h>
#include <ctfutb.h>
#include <wrl/client.h>
#include <atomic>
#include <functional>
#include <new>
#include <string>
#include <stdexcept>
#include "ethiopic/engine.hpp"

namespace ahh {
using Microsoft::WRL::ComPtr;
inline constexpr CLSID service_id = {0x43de28c4,0x96bb,0x44f6,{0x87,0xbd,0xc9,0x82,0x98,0xc2,0x9e,0xe7}};
inline constexpr GUID profile_id = {0xa2791df3,0x64c0,0x46b5,{0xb5,0x99,0x54,0xc7,0x9f,0x74,0x95,0x4f}};
inline constexpr GUID indicator_id = {0x9da05651,0xb32c,0x496f,{0xa8,0xd9,0xdb,0x75,0x66,0x5b,0xe5,0x9f}};
inline constexpr LANGID language_id = MAKELANGID(LANG_AMHARIC, SUBLANG_AMHARIC_ETHIOPIA);
inline constexpr wchar_t description[] = L"Ahh Ethiopic Keyboard";
extern HINSTANCE module;
extern std::atomic<long> objects;
extern std::atomic<long> locks;

// Every COM object, including queued edit sessions, keeps the DLL loaded.
class Lifetime {
public:
    Lifetime() { ++objects; }
    virtual ~Lifetime() { --objects; }
    ULONG retain() { return ++references_; }
    ULONG release() { const auto count = --references_; if (!count) delete this; return count; }
private:
    std::atomic<ULONG> references_{1};
};
#define AHH_REFCOUNT() \
    ULONG STDMETHODCALLTYPE AddRef() override { return retain(); } \
    ULONG STDMETHODCALLTYPE Release() override { return release(); }

template<class Function> HRESULT guarded(Function&& function) noexcept {
    try { return function(); }
    catch (const std::bad_alloc&) { return E_OUTOFMEMORY; }
    catch (...) { return E_FAIL; }
}
inline std::wstring utf16(std::u32string_view input) {
    std::wstring output;
    for (auto scalar : input) {
        if (scalar > 0x10ffff || (scalar >= 0xd800 && scalar <= 0xdfff)) throw std::invalid_argument("Invalid scalar");
        if (scalar < 0x10000) output.push_back(static_cast<wchar_t>(scalar));
        else { scalar -= 0x10000; output.push_back(static_cast<wchar_t>(0xd800 + (scalar >> 10))); output.push_back(static_cast<wchar_t>(0xdc00 + (scalar & 1023))); }
    }
    return output;
}
HRESULT create_service(REFIID iid, void** output);
HRESULT register_server();
HRESULT unregister_server();
}
