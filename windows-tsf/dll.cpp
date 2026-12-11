#include "common.hpp"

namespace ahh {
HINSTANCE module = nullptr;
std::atomic<long> objects{0}, locks{0};
class Factory final : public IClassFactory, public Lifetime {
public:
    AHH_REFCOUNT()
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** output) override {
        if (!output) return E_POINTER;
        *output = nullptr;
        if (iid != IID_IUnknown && iid != IID_IClassFactory) return E_NOINTERFACE;
        *output = static_cast<IClassFactory*>(this); AddRef(); return S_OK;
    }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer, REFIID iid, void** output) override {
        if (!output) return E_POINTER;
        *output = nullptr;
        return outer ? CLASS_E_NOAGGREGATION : create_service(iid, output);
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL lock) override {
        if (lock) { ++locks; return S_OK; }
        auto count = locks.load();
        while (count > 0) { if (locks.compare_exchange_weak(count, count - 1)) return S_OK; }
        return E_UNEXPECTED;
    }
};
}
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) ahh::module = instance;
    return TRUE;
}
extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID clsid, REFIID iid, void** output) {
    if (!output) return E_POINTER;
    *output = nullptr;
    if (clsid != ahh::service_id) return CLASS_E_CLASSNOTAVAILABLE;
    return ahh::guarded([&]() -> HRESULT {
        ahh::ComPtr<ahh::Factory> factory;
        factory.Attach(new ahh::Factory());
        return factory->QueryInterface(iid, output);
    });
}
extern "C" HRESULT WINAPI DllCanUnloadNow() { return ahh::objects == 0 && ahh::locks == 0 ? S_OK : S_FALSE; }
extern "C" HRESULT WINAPI DllRegisterServer() { return ahh::guarded(ahh::register_server); }
extern "C" HRESULT WINAPI DllUnregisterServer() { return ahh::guarded(ahh::unregister_server); }
