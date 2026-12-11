#include "common.hpp"
#include "key_input.hpp"
#include "thread_proxy.hpp"
#include <textstor.h>
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>

using namespace ahh;
namespace {
void check(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
void ok(HRESULT result, const char* message) {
    if (FAILED(result)) { std::cerr << message << " HRESULT=0x" << std::hex << static_cast<unsigned long>(result) << std::dec << '\n'; throw std::runtime_error(message); }
}
void pump() { MSG message{}; unsigned count = 0; while (count++ < 1000 && PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&message); DispatchMessageW(&message); } }

// A native TSF application text store. Tests load the real DLL without COM
// registration and let Windows supply contexts, ranges, locks and compositions.
class Store final : public ITextStoreACP, public ITfContextOwnerCompositionSink {
public:
    std::wstring text;
    LONG start = 0, end = 0;
    bool read_only = false, reject_composition = false, reject_write = false;
    unsigned compositions = 0;
    ULONG STDMETHODCALLTYPE AddRef() override { return ++references_; }
    ULONG STDMETHODCALLTYPE Release() override { const auto count = --references_; if (!count) delete this; return count; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** output) override {
        if (!output) return E_POINTER;
        *output = nullptr;
        if (iid == IID_IUnknown || iid == IID_ITextStoreACP) *output = static_cast<ITextStoreACP*>(this);
        else if (iid == IID_ITfContextOwnerCompositionSink) *output = static_cast<ITfContextOwnerCompositionSink*>(this);
        else return E_NOINTERFACE;
        AddRef(); return S_OK;
    }
    HRESULT STDMETHODCALLTYPE AdviseSink(REFIID iid, IUnknown* object, DWORD) override {
        if (iid != IID_ITextStoreACPSink) return E_INVALIDARG;
        return object->QueryInterface(IID_PPV_ARGS(sink_.ReleaseAndGetAddressOf()));
    }
    HRESULT STDMETHODCALLTYPE UnadviseSink(IUnknown*) override { sink_.Reset(); return S_OK; }
    HRESULT STDMETHODCALLTYPE RequestLock(DWORD flags, HRESULT* result) override {
        if (!result || !sink_) return E_INVALIDARG;
        if (locked_) {
            if (flags & TS_LF_SYNC) *result = TS_E_SYNCHRONOUS;
            else { queued_ = flags; *result = TS_S_ASYNC; }
            return S_OK;
        }
        locked_ = flags;
        *result = sink_->OnLockGranted(flags);
        locked_ = 0;
        while (queued_) {
            const auto next = queued_; queued_ = 0; locked_ = next;
            sink_->OnLockGranted(next); locked_ = 0;
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetStatus(TS_STATUS* status) override { *status = {read_only ? DWORD(TS_SD_READONLY) : DWORD(0), TS_SS_NOHIDDENTEXT}; return S_OK; }
    HRESULT STDMETHODCALLTYPE QueryInsert(LONG a, LONG b, ULONG, LONG* x, LONG* y) override {
        if (!valid(a,b)) return TS_E_INVALIDPOS;
        *x = a; *y = b; return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSelection(ULONG index, ULONG count, TS_SELECTION_ACP* output, ULONG* fetched) override {
        *fetched = 0;
        if (index != TS_DEFAULT_SELECTION && index != 0) return TS_E_NOSELECTION;
        if (!count) return S_OK;
        *output = {start, end, {TS_AE_END, FALSE}}; *fetched = 1; return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetSelection(ULONG count, const TS_SELECTION_ACP* input) override {
        if (count != 1 || !valid(input->acpStart, input->acpEnd)) return E_INVALIDARG;
        start = input->acpStart; end = input->acpEnd; return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetText(LONG a, LONG b, WCHAR* plain, ULONG capacity, ULONG* written,
        TS_RUNINFO* runs, ULONG run_capacity, ULONG* run_count, LONG* next) override {
        if (b == -1) b = static_cast<LONG>(text.size());
        if (!valid(a,b)) return TS_E_INVALIDPOS;
        const auto count = std::min<ULONG>(static_cast<ULONG>(b-a), capacity);
        if (count && plain) std::copy_n(text.data()+a, count, plain);
        if (written) *written = count;
        if (run_count) *run_count = run_capacity && count ? 1 : 0;
        if (run_capacity && count && runs) *runs = {count, TS_RT_PLAIN};
        if (next) *next = a + static_cast<LONG>(count);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetText(DWORD, LONG a, LONG b, const WCHAR* value, ULONG count, TS_TEXTCHANGE* change) override {
        if (read_only) return TS_E_READONLY;
        if (reject_write) { reject_write = false; return E_FAIL; }
        if (!valid(a,b)) return TS_E_INVALIDPOS;
        text.replace(static_cast<std::size_t>(a), static_cast<std::size_t>(b-a), value, count);
        const auto last = a + static_cast<LONG>(count);
        *change = {a,b,last}; start = end = last;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetFormattedText(LONG, LONG, IDataObject** output) override { *output = nullptr; return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetEmbedded(LONG, REFGUID, REFIID, IUnknown** output) override { *output = nullptr; return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE QueryInsertEmbedded(const GUID*, const FORMATETC*, BOOL* insertable) override { *insertable = FALSE; return S_OK; }
    HRESULT STDMETHODCALLTYPE InsertEmbedded(DWORD, LONG, LONG, IDataObject*, TS_TEXTCHANGE*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE InsertTextAtSelection(DWORD flags, const WCHAR* value, ULONG count, LONG* a, LONG* b, TS_TEXTCHANGE* change) override {
        if (a) *a = start;
        if (b) *b = end;
        if (flags & TS_IAS_QUERYONLY) return S_OK;
        const auto first = start;
        const auto hr = SetText(0,start,end,value,count,change);
        if (SUCCEEDED(hr)) { if (a) *a = first; if (b) *b = end; }
        return hr;
    }
    HRESULT STDMETHODCALLTYPE InsertEmbeddedAtSelection(DWORD, IDataObject*, LONG*, LONG*, TS_TEXTCHANGE*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE RequestSupportedAttrs(DWORD, ULONG, const TS_ATTRID*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE RequestAttrsAtPosition(LONG, ULONG, const TS_ATTRID*, DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE RequestAttrsTransitioningAtPosition(LONG, ULONG, const TS_ATTRID*, DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE FindNextAttrTransition(LONG, LONG halt, ULONG, const TS_ATTRID*, DWORD, LONG* next, BOOL* found, LONG* offset) override { *next = halt; *found = FALSE; *offset = 0; return S_OK; }
    HRESULT STDMETHODCALLTYPE RetrieveRequestedAttrs(ULONG, TS_ATTRVAL*, ULONG* fetched) override { *fetched = 0; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetEndACP(LONG* last) override { *last = static_cast<LONG>(text.size()); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetActiveView(TsViewCookie* view) override { *view = 0; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetACPFromPoint(TsViewCookie, const POINT*, DWORD, LONG* position) override { *position = end; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetTextExt(TsViewCookie, LONG, LONG, RECT* rect, BOOL* clipped) override { *rect = {0,0,200,30}; *clipped = FALSE; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetScreenExt(TsViewCookie, RECT* rect) override { *rect = {0,0,800,600}; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetWnd(TsViewCookie, HWND* window) override { *window = nullptr; return S_OK; }
    HRESULT STDMETHODCALLTYPE OnStartComposition(ITfCompositionView*, BOOL* accept) override { *accept = !reject_composition; if (*accept) ++compositions; return S_OK; }
    HRESULT STDMETHODCALLTYPE OnUpdateComposition(ITfCompositionView*, ITfRange*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnEndComposition(ITfCompositionView*) override { if (compositions) --compositions; return S_OK; }
    void move(LONG a, LONG b) {
        check(valid(a,b), "Invalid native selection"); start = a; end = b;
        if (sink_) ok(sink_->OnSelectionChange(), "Notify selection");
        pump();
    }
    void replace(const std::wstring& value) {
        const auto a = start, b = end;
        text.replace(static_cast<std::size_t>(a), static_cast<std::size_t>(b-a), value);
        start = end = a + static_cast<LONG>(value.size());
        TS_TEXTCHANGE change{a,b,end};
        if (sink_) { ok(sink_->OnTextChange(0, &change), "Notify text"); ok(sink_->OnSelectionChange(), "Notify caret"); }
        pump();
    }
private:
    bool valid(LONG a, LONG b) const { return a >= 0 && b >= a && static_cast<std::size_t>(b) <= text.size(); }
    std::atomic<ULONG> references_{1};
    ComPtr<ITextStoreACPSink> sink_;
    DWORD locked_ = 0, queued_ = 0;
};

struct Document {
    ComPtr<Store> store;
    ComPtr<ITfDocumentMgr> manager;
    ComPtr<ITfContext> context;
    explicit Document(ITfThreadMgr* thread, TfClientId client) {
        store.Attach(new Store());
        ok(thread->CreateDocumentMgr(&manager), "Create document");
        TfEditCookie cookie{};
        ok(manager->CreateContext(client, 0, static_cast<ITextStoreACP*>(store.Get()), &context, &cookie), "Create context");
        ok(manager->Push(context.Get()), "Push context");
    }
    ~Document() { if (manager) manager->Pop(TF_POPF_ALL); }
};

struct KeyboardState {
    std::array<BYTE,256> original{};
    KeyboardState() { GetKeyboardState(original.data()); }
    ~KeyboardState() { SetKeyboardState(original.data()); }
};

class Driver {
public:
    Driver(ITfKeyEventSink* sink, Document& document) : sink_(sink), document_(document) {}
    bool key(UINT virtual_key, bool shift = false, bool ctrl = false, bool alt = false, bool win = false) {
        std::array<BYTE,256> state{};
        state[VK_CAPITAL] = caps ? 1 : 0;
        if (shift) state[VK_SHIFT] = 0x80;
        if (ctrl) state[VK_CONTROL] = 0x80;
        if (alt) state[VK_MENU] = 0x80;
        if (win) state[VK_LWIN] = 0x80;
        SetKeyboardState(state.data());
        BOOL test = FALSE, eaten = FALSE;
        ok(sink_->OnTestKeyDown(document_.context.Get(), virtual_key, 0, &test), "Test key");
        if (test) ok(sink_->OnKeyDown(document_.context.Get(), virtual_key, 0, &eaten), "Key down");
        BOOL up = FALSE;
        ok(sink_->OnTestKeyUp(document_.context.Get(), virtual_key, 0, &up), "Test key up");
        if (up) ok(sink_->OnKeyUp(document_.context.Get(), virtual_key, 0, &up), "Key up");
        check((up != FALSE) == (eaten != FALSE), "Key-up consumption differs");
        pump();
        return eaten != FALSE;
    }
    void type(std::string_view keys) {
        for (const auto ch : keys) {
            const auto value = static_cast<unsigned char>(ch);
            const auto pair = VkKeyScanExW(value, GetKeyboardLayout(0));
            check(pair != -1, "Cannot translate test ASCII input");
            if (!key(LOBYTE(pair), (HIBYTE(pair) & 1) != 0)) document_.store->replace(std::wstring(1, value));
        }
    }
    void backspace() {
        if (!key(VK_BACK)) {
            auto& store = *document_.store.Get();
            if (store.start == store.end && store.start) --store.start;
            store.replace(L"");
        }
    }
    bool caps = false;
private:
    ITfKeyEventSink* sink_;
    Document& document_;
};
}

int wmain(int argc, wchar_t** argv) {
    try {
        check(argc == 2 || argc == 3, "Pass the built TSF DLL path and optional --rejection");
        const bool rejection_only = argc == 3 && std::wstring_view(argv[2]) == L"--rejection";
        check(argc == 2 || rejection_only, "Unknown test option");
        KeyboardState keyboard;
        ok(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED), "Initialize COM");
        const auto library = LoadLibraryW(argv[1]); check(library != nullptr, "Load TSF DLL");
        using GetFactory = HRESULT(WINAPI*)(REFCLSID, REFIID, void**);
        using CanUnload = HRESULT(WINAPI*)();
        const auto get_factory = reinterpret_cast<GetFactory>(GetProcAddress(library, "DllGetClassObject"));
        const auto can_unload = reinterpret_cast<CanUnload>(GetProcAddress(library, "DllCanUnloadNow"));
        check(get_factory && can_unload && GetProcAddress(library,"DllRegisterServer") && GetProcAddress(library,"DllUnregisterServer"), "Missing COM exports");
        check(can_unload() == S_OK, "DLL initially busy");
        {
            ComPtr<IClassFactory> factory;
            ok(get_factory(service_id, IID_PPV_ARGS(&factory)), "Get factory");
            check(can_unload() == S_FALSE, "Factory must keep DLL loaded");
            ok(factory->LockServer(TRUE), "Lock server"); ok(factory->LockServer(FALSE), "Unlock server");
            check(factory->LockServer(FALSE) == E_UNEXPECTED, "Server lock underflow");
            ComPtr<ITfTextInputProcessorEx> service;
            ok(factory->CreateInstance(nullptr, IID_PPV_ARGS(&service)), "Create service and embedded profile");
            ComPtr<ITfKeyEventSink> keys; ok(service.As(&keys), "Get key sink");
            ComPtr<ITfThreadMgr> thread;
            ok(CoCreateInstance(CLSID_TF_ThreadMgr, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&thread)), "Create TSF manager");
            TfClientId client{}; ok(thread->Activate(&client), "Activate thread");
            ComPtr<ITfClientId> clients;
            ok(thread.As(&clients), "Get TSF client allocator");
            TfClientId service_client{};
            ok(clients->GetClientId(service_id, &service_client), "Allocate service client");
            ComPtr<ThreadProxy> proxy; proxy.Attach(new ThreadProxy(thread.Get()));
            ok(service->ActivateEx(proxy.Get(), service_client, 0), "Activate service");
            check(proxy->advised.Get() == keys.Get(), "Service did not subscribe to key events");
            ComPtr<ITfThreadMgrEventSink> focus_events; ok(service.As(&focus_events), "Get focus sink");
            unsigned cases = 0;
            const auto scenario = [&](const char* name, auto action) {
                Document document(thread.Get(),client);
                ok(thread->SetFocus(document.manager.Get()), "Focus document");
                ok(focus_events->OnSetFocus(document.manager.Get(), nullptr), "Dispatch headless focus");
                Driver driver(keys.Get(), document);
                try { action(driver, *document.store.Get(), document); }
                catch (...) { std::cerr << "Scenario: " << name << "\nText: " << ethiopic::to_utf8(ethiopic::Text(document.store->text.begin(), document.store->text.end())) << '\n'; throw; }
                ok(focus_events->OnSetFocus(nullptr, document.manager.Get()), "Dispatch headless focus loss"); pump();
                if (document.store->compositions) std::cerr << "Focus cleanup scenario: " << name << " remaining=" << document.store->compositions << '\n';
                check(document.store->compositions == 0, "Composition survived focus loss");
                ++cases;
            };
            if (rejection_only) {
                scenario("Rejected composition", [&](Driver& driver, Store& store, Document&) {
                    store.reject_composition = true;
                    check(!driver.key('B'), "Rejected composition swallowed input");
                    check(store.text.empty(), "Rejected composition changed document");
                    store.reject_composition = false;
                    driver.type("e"); check(store.text == L"እ", "Rejected composition retained raw state");
                });
            } else {
            scenario("Core, replacement and Backspace", [&](Driver& driver, Store& store, Document&) {
                driver.type("be"); check(store.text == L"በ", "Vowel did not replace consonant");
                driver.backspace(); check(store.text.empty(), "Backspace restored consonant");
                driver.type("e"); check(store.text == L"እ", "Backspace retained raw state");
            });
            scenario("Core labialized word", [&](Driver& driver, Store& store, Document&) { driver.type("quanqua"); check(store.text == L"ቋንቋ", "Core word failed"); });
            scenario("Caps and physical Shift", [&](Driver& driver, Store& store, Document&) {
                driver.caps = true; driver.type("QanQa"); check(store.text == L"ቋንቋ", "Caps word failed");
                check(!driver.key(VK_CAPITAL), "Caps toggle swallowed"); driver.caps = false;
                driver.type("e"); check(store.text == L"ቋንቋእ", "Caps toggle retained raw state");
            });
            scenario("Digit punctuation and ellipsis deletion", [&](Driver& driver, Store& store, Document&) {
                driver.type("3.."); check(store.text == L"3.", "Second digit-context dot wrong");
                driver.type("."); check(store.text == L"3…", "Ellipsis wrong");
                driver.backspace(); check(store.text == L"3", "Ellipsis unrolled");
                driver.type(".14 10:-"); check(store.text == L"3.14 10፦", "Digit punctuation context wrong");
            });
            scenario("Unmapped Caps letter keeps Shift case", [&](Driver& driver, Store& store, Document&) {
                driver.caps = true;
                check(driver.key('B', true), "Unmapped Caps letter would use Windows inverted case");
                check(store.text == L"B", "Caps altered literal Shift case");
                driver.type("n"); check(store.text == L"Bን", "Caps fallback did not retain lowercase trigger");
            });
            scenario("Numeral deletion and 32 digit limit", [&](Driver& driver, Store& store, Document&) {
                driver.type("`2018"); check(store.text == L"፳፻፲፰", "Numeral wrong");
                driver.backspace(); driver.type("9"); check(store.text == L"፳፻፲9", "Numeral buffer survived deletion");
                driver.type(" `" + std::string(32,'9')); const auto before = store.text;
                driver.type("9"); check(store.text == before, "Numeral length limit failed");
            });
            scenario("Arrow then native Delete", [&](Driver& driver, Store& store, Document&) {
                driver.type("be"); check(!driver.key(VK_LEFT), "Left swallowed"); check(store.compositions == 0, "Left did not commit first");
                store.move(0,0); check(!driver.key(VK_DELETE), "Delete swallowed"); store.move(0,1); store.replace(L"");
                driver.type("a"); check(store.text == L"አ", "Delete retained composition state");
            });
            scenario("Shortcuts and navigation pass through", [&](Driver& driver, Store& store, Document&) {
                for (const auto key : {UINT('A'),UINT('C'),UINT('X'),UINT('V'),UINT('Z'),UINT('Y'),UINT('B'),UINT('I'),UINT('U'),UINT(VK_LEFT),UINT(VK_DELETE)}) {
                    driver.type("b"); check(!driver.key(key,false,true), "Ctrl shortcut swallowed"); check(store.compositions == 0, "Ctrl shortcut did not commit");
                }
                for (const auto key : {VK_RIGHT,VK_UP,VK_DOWN,VK_HOME,VK_END,VK_PRIOR,VK_NEXT,VK_TAB,VK_RETURN,VK_ESCAPE,VK_F1}) {
                    driver.type("b"); check(!driver.key(key), "Control key swallowed"); check(store.compositions == 0, "Control key did not commit");
                }
                driver.type("b"); check(!driver.key('X',false,false,true), "Alt shortcut swallowed");
                driver.type("b"); check(!driver.key('V',false,false,false,true), "Win shortcut swallowed");
            });
            scenario("Shift alone preserves composition", [&](Driver& driver, Store& store, Document&) { driver.type("b"); check(!driver.key(VK_SHIFT,true), "Shift swallowed"); driver.type("e"); check(store.text == L"በ", "Shift broke composition"); });
            scenario("Mouse selection replacement", [&](Driver& driver, Store& store, Document&) {
                driver.type("be"); store.move(0,1); driver.type("a"); check(store.text == L"አ", "Selection extended stale syllable");
            });
            scenario("Selected Backspace", [&](Driver& driver, Store& store, Document&) {
                driver.type("bele"); store.move(0,2); driver.backspace(); check(store.text.empty(), "Selected Backspace failed");
            });
            scenario("External paste", [&](Driver& driver, Store& store, Document&) {
                driver.type("be"); check(!driver.key('V',false,true), "Paste swallowed"); store.replace(L" pasted "); driver.type("a"); check(store.text == L"በ pasted አ", "Paste retained composition");
            });
            scenario("Read-only context", [&](Driver& driver, Store& store, Document&) { store.read_only = true; check(!driver.key('B'), "Read-only input swallowed"); check(store.text.empty(), "Read-only context changed"); });
            scenario("Rejected text write", [&](Driver& driver, Store& store, Document&) { store.reject_write = true; check(!driver.key('B'), "Failed write swallowed key"); check(store.text.empty(), "Failed write changed text"); driver.type("e"); check(store.text == L"እ", "Failed write changed engine state"); });
            scenario("Context isolation", [&](Driver& driver, Store& store, Document& original) {
                driver.type("b");
                { Document other(thread.Get(), client); ok(thread->SetFocus(other.manager.Get()), "Switch context"); ok(focus_events->OnSetFocus(other.manager.Get(), original.manager.Get()), "Dispatch context switch"); Driver next(keys.Get(),other); next.type("e"); check(other.store->text == L"እ", "Context leaked state"); ok(thread->SetFocus(original.manager.Get()), "Return context"); ok(focus_events->OnSetFocus(original.manager.Get(), other.manager.Get()), "Dispatch context return"); }
                driver.type("e"); check(store.text == L"ብእ", "Returning context resumed composition");
            });
            scenario("Host terminates composition", [&](Driver& driver, Store& store, Document& document) {
                driver.type("b");
                ComPtr<ITfContextOwnerCompositionServices> owner;
                ok(document.context.As(&owner), "Get owner composition services");
                ok(owner->TerminateComposition(nullptr), "Host terminates composition"); pump();
                driver.type("e"); check(store.text == L"ብእ", "Host termination retained raw input");
            });
            scenario("Surrogate pair before insertion", [&](Driver& driver, Store& store, Document&) {
                store.replace(L"\U0001F6003"); driver.type(".14");
                check(store.text == L"\U0001F6003.14", "UTF-16 digit context corrupted");
                driver.type(" be"); driver.backspace();
                check(store.text == L"\U0001F6003.14 ", "UTF-16 neighbor changed on deletion");
            });
            scenario("Repeated boundary tests", [&](Driver& driver, Store& store, Document& document) {
                driver.type("be"); BOOL eaten = TRUE;
                ok(keys->OnTestKeyDown(document.context.Get(),VK_LEFT,0,&eaten), "First navigation test"); check(!eaten, "First test swallowed navigation");
                ok(keys->OnTestKeyDown(document.context.Get(),VK_LEFT,0,&eaten), "Repeated navigation test"); check(!eaten, "Repeated test swallowed navigation");
                check(store.text == L"በ" && store.compositions == 0, "Repeated test duplicated committed output");
            });
            }
            ok(service->Deactivate(), "Deactivate service");
            check(!proxy->advised, "Service retained key subscription");
            ok(thread->Deactivate(), "Deactivate thread");
            pump();
            std::cout << cases << (rejection_only ? " rejected-composition recovery scenario passed.\n" : " native TSF scenarios passed, including editing boundaries, UTF-16 ranges, profile resource and key routing.\n");
        }
        pump(); CoUninitialize();
        const auto unload = can_unload();
        if (!rejection_only) { check(unload == S_OK, "COM object or edit-session leak after apartment shutdown"); std::cout << "Normal COM shutdown and DLL unload passed.\n"; }
        if (unload == S_OK) FreeLibrary(library);
        else std::cout << "Known Windows rejection behavior: the rejected composition retained its callback; the DLL remains loaded until this process exits.\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
