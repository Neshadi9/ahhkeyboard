#include "common.hpp"
#include <vector>

namespace ahh {
namespace {
struct ComApartment {
    HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ~ComApartment() { if (SUCCEEDED(result)) CoUninitialize(); }
};
struct RegistryKey {
    HKEY value = nullptr;
    ~RegistryKey() { if (value) RegCloseKey(value); }
};
std::wstring class_path() {
    wchar_t guid[40]{};
    StringFromGUID2(service_id, guid, 40);
    return std::wstring(L"Software\\Classes\\CLSID\\") + guid;
}
std::wstring module_path() {
    std::wstring path(32768, L'\0');
    const auto count = GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
    if (!count || count >= path.size()) throw std::runtime_error("Cannot resolve DLL path");
    path.resize(count); return path;
}
LSTATUS set_string(HKEY key, const wchar_t* name, const std::wstring& value) {
    return RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()), static_cast<DWORD>((value.size()+1) * sizeof(wchar_t)));
}
HRESULT same_registration(const std::wstring& path, bool& exists) {
    exists = false;
    DWORD bytes = 0;
    const auto key = class_path() + L"\\InprocServer32";
    auto status = RegGetValueW(HKEY_LOCAL_MACHINE, key.c_str(), nullptr, RRF_RT_REG_SZ, nullptr, nullptr, &bytes);
    if (status == ERROR_FILE_NOT_FOUND || status == ERROR_PATH_NOT_FOUND) return S_OK;
    if (status != ERROR_SUCCESS) return HRESULT_FROM_WIN32(status);
    std::vector<wchar_t> buffer(bytes / sizeof(wchar_t) + 1);
    status = RegGetValueW(HKEY_LOCAL_MACHINE, key.c_str(), nullptr, RRF_RT_REG_SZ, nullptr, buffer.data(), &bytes);
    if (status != ERROR_SUCCESS) return HRESULT_FROM_WIN32(status);
    exists = true;
    return _wcsicmp(buffer.data(), path.c_str()) == 0 ? S_OK : HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS);
}
constexpr const GUID* categories[] = {&GUID_TFCAT_TIP_KEYBOARD, &GUID_TFCAT_TIPCAP_SYSTRAYSUPPORT};
HRESULT remove_profile(ITfInputProcessorProfileMgr* profiles) {
    ComPtr<IEnumTfInputProcessorProfiles> entries;
    auto hr = profiles->EnumProfiles(language_id, &entries);
    if (FAILED(hr)) return hr;
    TF_INPUTPROCESSORPROFILE entry{};
    ULONG fetched = 0;
    while ((hr = entries->Next(1, &entry, &fetched)) == S_OK && fetched) {
        if (entry.dwProfileType == TF_PROFILETYPE_INPUTPROCESSOR && entry.clsid == service_id && entry.guidProfile == profile_id)
            return profiles->UnregisterProfile(service_id, language_id, profile_id, 0);
    }
    return FAILED(hr) ? hr : S_OK;
}
HRESULT remove_category(ITfCategoryMgr* manager, REFGUID category) {
    ComPtr<IEnumGUID> entries;
    auto hr = manager->EnumItemsInCategory(category, &entries);
    if (FAILED(hr)) return hr;
    GUID entry{};
    ULONG fetched = 0;
    while ((hr = entries->Next(1, &entry, &fetched)) == S_OK && fetched) {
        if (entry == service_id) return manager->UnregisterCategory(service_id, category, service_id);
    }
    return FAILED(hr) ? hr : S_OK;
}
}

HRESULT register_server() {
    ComApartment apartment;
    if (FAILED(apartment.result) && apartment.result != RPC_E_CHANGED_MODE) return apartment.result;
    const auto path = module_path();
    bool existed = false;
    auto hr = same_registration(path, existed);
    if (FAILED(hr)) return hr;
    ComPtr<ITfInputProcessorProfileMgr> profiles;
    ComPtr<ITfCategoryMgr> category;
    hr = CoCreateInstance(CLSID_TF_InputProcessorProfiles, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&profiles));
    if (SUCCEEDED(hr)) hr = CoCreateInstance(CLSID_TF_CategoryMgr, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&category));
    if (FAILED(hr)) return hr;
    // Refuse to redirect an existing installation at a different path.
    RegistryKey key;
    const auto subkey = class_path() + L"\\InprocServer32";
    auto status = RegCreateKeyExW(HKEY_LOCAL_MACHINE, subkey.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key.value, nullptr);
    if (status != ERROR_SUCCESS) return HRESULT_FROM_WIN32(status);
    status = set_string(key.value, nullptr, path);
    if (status == ERROR_SUCCESS) status = set_string(key.value, L"ThreadingModel", L"Apartment");
    hr = HRESULT_FROM_WIN32(status);
    if (SUCCEEDED(hr)) hr = profiles->RegisterProfile(service_id, language_id, profile_id, description,
        static_cast<ULONG>(std::size(description)-1), path.c_str(), static_cast<ULONG>(path.size()), 0, nullptr, 0, TRUE, 0);
    if (SUCCEEDED(hr)) {
        for (const auto guid : categories) { hr = category->RegisterCategory(service_id, *guid, service_id); if (FAILED(hr)) break; }
    }
    if (FAILED(hr) && !existed) {
        for (const auto guid : categories) category->UnregisterCategory(service_id, *guid, service_id);
        profiles->UnregisterProfile(service_id, language_id, profile_id, 0);
        RegDeleteTreeW(HKEY_LOCAL_MACHINE, class_path().c_str());
    }
    return hr;
}

HRESULT unregister_server() {
    ComApartment apartment;
    if (FAILED(apartment.result) && apartment.result != RPC_E_CHANGED_MODE) return apartment.result;
    bool exists = false;
    auto hr = same_registration(module_path(), exists);
    if (FAILED(hr)) return hr;
    ComPtr<ITfInputProcessorProfileMgr> profiles;
    ComPtr<ITfCategoryMgr> category;
    hr = CoCreateInstance(CLSID_TF_InputProcessorProfiles, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&profiles));
    if (SUCCEEDED(hr)) hr = CoCreateInstance(CLSID_TF_CategoryMgr, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&category));
    if (FAILED(hr)) return hr;
    // Check existence because profile/category data can be shared across
    // architectures. Preserve failures so the installer retains DLLs for retry.
    hr = remove_profile(profiles.Get());
    if (FAILED(hr)) return hr;
    for (const auto guid : categories) {
        hr = remove_category(category.Get(), *guid);
        if (FAILED(hr)) return hr;
    }
    const auto status = RegDeleteTreeW(HKEY_LOCAL_MACHINE, class_path().c_str());
    return status == ERROR_FILE_NOT_FOUND || status == ERROR_PATH_NOT_FOUND ? S_OK : HRESULT_FROM_WIN32(status);
}
}
