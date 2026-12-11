#pragma once
#include "common.hpp"

// Only foreground key registration is substituted: Windows rejects it for an
// uninstalled TIP. Document managers, contexts, edit locks, ranges, event sinks
// and compositions are supplied by the real thread manager. Keys are dispatched
// explicitly by the test driver. Installation/activation is a manual check.
class ThreadProxy final : public ITfThreadMgr, public ITfKeystrokeMgr {
public:
    explicit ThreadProxy(ITfThreadMgr* real) : real_(real) { real_.As(&keys_); }
    ahh::ComPtr<ITfKeyEventSink> advised;
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override { const auto count = --refs_; if (!count) delete this; return count; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** output) override {
        if (!output) return E_POINTER;
        *output = nullptr;
        if (iid == IID_IUnknown || iid == IID_ITfThreadMgr) *output = static_cast<ITfThreadMgr*>(this);
        else if (iid == IID_ITfKeystrokeMgr) *output = static_cast<ITfKeystrokeMgr*>(this);
        else return real_->QueryInterface(iid, output);
        AddRef(); return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Activate(TfClientId* id) override { return real_->Activate(id); }
    HRESULT STDMETHODCALLTYPE Deactivate() override { return real_->Deactivate(); }
    HRESULT STDMETHODCALLTYPE CreateDocumentMgr(ITfDocumentMgr** value) override { return real_->CreateDocumentMgr(value); }
    HRESULT STDMETHODCALLTYPE EnumDocumentMgrs(IEnumTfDocumentMgrs** value) override { return real_->EnumDocumentMgrs(value); }
    HRESULT STDMETHODCALLTYPE GetFocus(ITfDocumentMgr** value) override { return real_->GetFocus(value); }
    HRESULT STDMETHODCALLTYPE SetFocus(ITfDocumentMgr* value) override { return real_->SetFocus(value); }
    HRESULT STDMETHODCALLTYPE AssociateFocus(HWND window, ITfDocumentMgr* next, ITfDocumentMgr** previous) override { return real_->AssociateFocus(window,next,previous); }
    HRESULT STDMETHODCALLTYPE IsThreadFocus(BOOL* value) override { return real_->IsThreadFocus(value); }
    HRESULT STDMETHODCALLTYPE GetFunctionProvider(REFCLSID id, ITfFunctionProvider** value) override { return real_->GetFunctionProvider(id,value); }
    HRESULT STDMETHODCALLTYPE EnumFunctionProviders(IEnumTfFunctionProviders** value) override { return real_->EnumFunctionProviders(value); }
    HRESULT STDMETHODCALLTYPE GetGlobalCompartment(ITfCompartmentMgr** value) override { return real_->GetGlobalCompartment(value); }
    HRESULT STDMETHODCALLTYPE AdviseKeyEventSink(TfClientId client, ITfKeyEventSink* sink, BOOL foreground) override {
        if (!client || !sink || !foreground || advised) return E_INVALIDARG;
        advised = sink; client_ = client; return S_OK;
    }
    HRESULT STDMETHODCALLTYPE UnadviseKeyEventSink(TfClientId client) override { if (client != client_) return E_INVALIDARG; advised.Reset(); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetForeground(CLSID* value) override { return keys_->GetForeground(value); }
    HRESULT STDMETHODCALLTYPE TestKeyDown(WPARAM key, LPARAM data, BOOL* eaten) override { return keys_->TestKeyDown(key,data,eaten); }
    HRESULT STDMETHODCALLTYPE TestKeyUp(WPARAM key, LPARAM data, BOOL* eaten) override { return keys_->TestKeyUp(key,data,eaten); }
    HRESULT STDMETHODCALLTYPE KeyDown(WPARAM key, LPARAM data, BOOL* eaten) override { return keys_->KeyDown(key,data,eaten); }
    HRESULT STDMETHODCALLTYPE KeyUp(WPARAM key, LPARAM data, BOOL* eaten) override { return keys_->KeyUp(key,data,eaten); }
    HRESULT STDMETHODCALLTYPE GetPreservedKey(ITfContext* context, const TF_PRESERVEDKEY* key, GUID* guid) override { return keys_->GetPreservedKey(context,key,guid); }
    HRESULT STDMETHODCALLTYPE IsPreservedKey(REFGUID guid, const TF_PRESERVEDKEY* key, BOOL* value) override { return keys_->IsPreservedKey(guid,key,value); }
    HRESULT STDMETHODCALLTYPE PreserveKey(TfClientId id, REFGUID guid, const TF_PRESERVEDKEY* key, const WCHAR* description, ULONG count) override { return keys_->PreserveKey(id,guid,key,description,count); }
    HRESULT STDMETHODCALLTYPE UnpreserveKey(REFGUID guid, const TF_PRESERVEDKEY* key) override { return keys_->UnpreserveKey(guid,key); }
    HRESULT STDMETHODCALLTYPE SetPreservedKeyDescription(REFGUID guid, const WCHAR* description, ULONG count) override { return keys_->SetPreservedKeyDescription(guid,description,count); }
    HRESULT STDMETHODCALLTYPE GetPreservedKeyDescription(REFGUID guid, BSTR* description) override { return keys_->GetPreservedKeyDescription(guid,description); }
    HRESULT STDMETHODCALLTYPE SimulatePreservedKey(ITfContext* context, REFGUID guid, BOOL* eaten) override { return keys_->SimulatePreservedKey(context,guid,eaten); }
private:
    std::atomic<ULONG> refs_{1};
    ahh::ComPtr<ITfThreadMgr> real_;
    ahh::ComPtr<ITfKeystrokeMgr> keys_;
    TfClientId client_ = TF_CLIENTID_NULL;
};
