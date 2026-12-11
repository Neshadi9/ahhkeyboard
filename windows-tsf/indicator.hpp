#pragma once
#include "common.hpp"
#include <olectl.h>

namespace ahh {
// A read-only layer label. Caps Lock remains the only layer switch.
class Indicator final : public ITfLangBarItemButton, public ITfSource, public Lifetime {
public:
    AHH_REFCOUNT()
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** output) override {
        if (!output) return E_POINTER;
        *output = nullptr;
        if (iid == IID_IUnknown || iid == IID_ITfLangBarItem || iid == IID_ITfLangBarItemButton) *output = static_cast<ITfLangBarItemButton*>(this);
        else if (iid == IID_ITfSource) *output = static_cast<ITfSource*>(this);
        else return E_NOINTERFACE;
        AddRef(); return S_OK;
    }
    void update(bool caps, const std::optional<std::string>& message = {}) {
        const auto label = caps ? L"Caps / Extended" : L"Core";
        auto tooltip = std::wstring(description) + L": " + label + L". Use Caps Lock to change layers.";
        if (message) tooltip += L" " + utf16(ethiopic::from_utf8(*message));
        if (text_ == label && tooltip_ == tooltip) return;
        text_ = label; tooltip_ = std::move(tooltip);
        if (sink_) sink_->OnUpdate(TF_LBI_TEXT | TF_LBI_TOOLTIP);
    }
    HRESULT STDMETHODCALLTYPE GetInfo(TF_LANGBARITEMINFO* info) override {
        if (!info) return E_POINTER;
        *info = {}; info->clsidService = service_id; info->guidItem = indicator_id;
        info->dwStyle = TF_LBI_STYLE_BTN_BUTTON | TF_LBI_STYLE_SHOWNINTRAY;
        wcscpy_s(info->szDescription, description); return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetStatus(DWORD* status) override { if (!status) return E_POINTER; *status = hidden_ ? TF_LBI_STATUS_HIDDEN : 0; return S_OK; }
    HRESULT STDMETHODCALLTYPE Show(BOOL show) override { hidden_ = !show; if (sink_) sink_->OnUpdate(TF_LBI_STATUS); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetTooltipString(BSTR* output) override { return string(tooltip_, output); }
    HRESULT STDMETHODCALLTYPE GetText(BSTR* output) override { return string(text_, output); }
    HRESULT STDMETHODCALLTYPE OnClick(TfLBIClick, POINT, const RECT*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE InitMenu(ITfMenu*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnMenuSelect(UINT) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetIcon(HICON* output) override {
        if (!output) return E_POINTER;
        *output = CopyIcon(LoadIconW(nullptr, IDI_APPLICATION));
        return *output ? S_OK : E_FAIL;
    }
    HRESULT STDMETHODCALLTYPE AdviseSink(REFIID iid, IUnknown* object, DWORD* cookie) override {
        if (!object || !cookie) return E_POINTER;
        *cookie = TF_INVALID_COOKIE;
        if (iid != IID_ITfLangBarItemSink) return CONNECT_E_CANNOTCONNECT;
        if (sink_) return CONNECT_E_ADVISELIMIT;
        const auto hr = object->QueryInterface(IID_PPV_ARGS(&sink_));
        if (SUCCEEDED(hr)) *cookie = 1;
        return hr;
    }
    HRESULT STDMETHODCALLTYPE UnadviseSink(DWORD cookie) override {
        if (cookie != 1 || !sink_) return CONNECT_E_NOCONNECTION;
        sink_.Reset(); return S_OK;
    }
private:
    static HRESULT string(const std::wstring& value, BSTR* output) {
        if (!output) return E_POINTER;
        *output = SysAllocStringLen(value.data(), static_cast<UINT>(value.size()));
        return *output ? S_OK : E_OUTOFMEMORY;
    }
    bool hidden_ = false;
    std::wstring text_ = L"Core";
    std::wstring tooltip_ = std::wstring(description) + L": Core. Use Caps Lock to change layers.";
    ComPtr<ITfLangBarItemSink> sink_;
};
}
