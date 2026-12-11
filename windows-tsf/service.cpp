#include "common.hpp"
#include "key_input.hpp"
#include "indicator.hpp"
#include <array>
#include <memory>

namespace ahh {
namespace {
class EditSession final : public ITfEditSession, public Lifetime {
public:
    explicit EditSession(std::function<HRESULT(TfEditCookie)> action) : action_(std::move(action)) {}
    AHH_REFCOUNT()
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** output) override {
        if (!output) return E_POINTER;
        *output = nullptr;
        if (iid != IID_IUnknown && iid != IID_ITfEditSession) return E_NOINTERFACE;
        *output = static_cast<ITfEditSession*>(this); AddRef(); return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DoEditSession(TfEditCookie cookie) override { return guarded([&] { return action_(cookie); }); }
private:
    std::function<HRESULT(TfEditCookie)> action_;
};

struct ContextState {
    ContextState(ITfContext* value, std::shared_ptr<const ethiopic::Tables> tables) : context(value), engine(std::move(tables)) {}
    ComPtr<ITfContext> context;
    ComPtr<ITfComposition> composition;
    ethiopic::Engine engine;
    DWORD sink_cookie = TF_INVALID_COOKIE;
    bool pending_end = false;
};

bool compartment_set(ITfContext* context, REFGUID guid) {
    ComPtr<ITfCompartmentMgr> manager;
    ComPtr<ITfCompartment> compartment;
    if (FAILED(context->QueryInterface(IID_PPV_ARGS(&manager))) || FAILED(manager->GetCompartment(guid, &compartment))) return false;
    VARIANT value; VariantInit(&value);
    const auto hr = compartment->GetValue(&value);
    const bool enabled = SUCCEEDED(hr) && value.vt == VT_I4 && value.lVal != 0;
    VariantClear(&value);
    return enabled;
}

HRESULT selection(ITfContext* context, TfEditCookie cookie, ComPtr<ITfRange>& range) {
    TF_SELECTION selected{};
    ULONG fetched = 0;
    const auto hr = context->GetSelection(cookie, TF_DEFAULT_SELECTION, 1, &selected, &fetched);
    if (FAILED(hr)) return hr;
    if (fetched != 1 || !selected.range) return E_FAIL;
    range.Attach(selected.range);
    return S_OK;
}

bool caret_at_end(ITfContext* context, ITfComposition* composition, TfEditCookie cookie) {
    ComPtr<ITfRange> selected, range;
    BOOL empty = FALSE;
    LONG compare = -1;
    return SUCCEEDED(selection(context, cookie, selected)) && SUCCEEDED(selected->IsEmpty(cookie, &empty)) && empty &&
        SUCCEEDED(composition->GetRange(&range)) && SUCCEEDED(selected->CompareStart(cookie, range.Get(), TF_ANCHOR_END, &compare)) && compare == 0;
}

std::optional<char32_t> preceding(ITfRange* insertion, TfEditCookie cookie) {
    ComPtr<ITfRange> range;
    if (FAILED(insertion->Clone(&range)) || FAILED(range->Collapse(cookie, TF_ANCHOR_START))) return {};
    LONG shifted = 0;
    if (FAILED(range->ShiftStart(cookie, -2, &shifted, nullptr))) return {};
    WCHAR buffer[2]{}; ULONG count = 0;
    if (FAILED(range->GetText(cookie, 0, buffer, 2, &count)) || !count) return {};
    const auto last = static_cast<char32_t>(buffer[count-1]);
    if (last >= 0xdc00 && last <= 0xdfff) {
        if (count < 2 || buffer[0] < 0xd800 || buffer[0] > 0xdbff) return {};
        return 0x10000 + ((buffer[0] - 0xd800) << 10) + last - 0xdc00;
    }
    if (last >= 0xd800 && last <= 0xdbff) return {};
    return last;
}

class Service final : public ITfTextInputProcessorEx, public ITfKeyEventSink,
    public ITfCompositionSink, public ITfThreadMgrEventSink, public ITfTextEditSink,
    public ITfThreadFocusSink, public Lifetime {
public:
    explicit Service(std::shared_ptr<const ethiopic::Tables> tables) : tables_(std::move(tables)) {}
    AHH_REFCOUNT()
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** output) override {
        if (!output) return E_POINTER;
        *output = nullptr;
        if (iid == IID_IUnknown || iid == IID_ITfTextInputProcessor || iid == IID_ITfTextInputProcessorEx) *output = static_cast<ITfTextInputProcessorEx*>(this);
        else if (iid == IID_ITfKeyEventSink) *output = static_cast<ITfKeyEventSink*>(this);
        else if (iid == IID_ITfCompositionSink) *output = static_cast<ITfCompositionSink*>(this);
        else if (iid == IID_ITfThreadMgrEventSink) *output = static_cast<ITfThreadMgrEventSink*>(this);
        else if (iid == IID_ITfTextEditSink) *output = static_cast<ITfTextEditSink*>(this);
        else if (iid == IID_ITfThreadFocusSink) *output = static_cast<ITfThreadFocusSink*>(this);
        else return E_NOINTERFACE;
        AddRef(); return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Activate(ITfThreadMgr* manager, TfClientId client) override { return ActivateEx(manager, client, 0); }
    HRESULT STDMETHODCALLTYPE ActivateEx(ITfThreadMgr* manager, TfClientId client, DWORD flags) override {
        if (!manager || client == TF_CLIENTID_NULL) return E_INVALIDARG;
        if (manager_) return E_UNEXPECTED;
        const auto activation = guarded([&]() -> HRESULT {
            manager_ = manager; client_ = client; secure_ = (flags & TF_TMAE_SECUREMODE) != 0;
            HRESULT hr = manager_.As(&keys_);
            if (SUCCEEDED(hr)) hr = keys_->AdviseKeyEventSink(client_, this, TRUE);
            keys_advised_ = SUCCEEDED(hr);
            if (SUCCEEDED(hr)) hr = manager_.As(&source_);
            if (SUCCEEDED(hr)) hr = source_->AdviseSink(IID_ITfThreadMgrEventSink, static_cast<ITfThreadMgrEventSink*>(this), &manager_cookie_);
            if (SUCCEEDED(hr)) hr = source_->AdviseSink(IID_ITfThreadFocusSink, static_cast<ITfThreadFocusSink*>(this), &focus_cookie_);
            if (FAILED(hr)) { Deactivate(); return hr; }
            indicator_.Attach(new Indicator());
            indicator_->update((GetKeyState(VK_CAPITAL) & 1) != 0);
            // A hidden language bar is allowed; it must not disable typing.
            if (SUCCEEDED(manager_.As(&bar_))) indicator_added_ = SUCCEEDED(bar_->AddItem(indicator_.Get()));
            ComPtr<ITfDocumentMgr> document;
            if (SUCCEEDED(manager_->GetFocus(&document)) && document) return focus_document(document.Get());
            return S_OK;
        });
        if (FAILED(activation)) Deactivate();
        return activation;
    }
    HRESULT STDMETHODCALLTYPE Deactivate() override {
        return guarded([&]() -> HRESULT {
            detach();
            if (indicator_added_ && bar_) bar_->RemoveItem(indicator_.Get());
            indicator_added_ = false; bar_.Reset(); indicator_.Reset();
            if (source_) {
                if (manager_cookie_ != TF_INVALID_COOKIE) source_->UnadviseSink(manager_cookie_);
                if (focus_cookie_ != TF_INVALID_COOKIE) source_->UnadviseSink(focus_cookie_);
            }
            manager_cookie_ = focus_cookie_ = TF_INVALID_COOKIE;
            if (keys_ && keys_advised_) keys_->UnadviseKeyEventSink(client_);
            keys_advised_ = false; keys_.Reset(); source_.Reset(); manager_.Reset();
            client_ = TF_CLIENTID_NULL; eaten_.fill(false);
            return S_OK;
        });
    }

    HRESULT STDMETHODCALLTYPE OnTestKeyDown(ITfContext* context, WPARAM key, LPARAM, BOOL* eaten) override {
        if (!eaten) return E_POINTER;
        *eaten = FALSE;
        return guarded([&]() -> HRESULT {
            if (!manager_ || !context) return S_OK;
            attach(context);
            if (!active_) return S_OK;
            const auto input = current_key(key);
            if (!enabled(context)) { request_end(active_, true); return S_OK; }
            if (input.kind == KeyKind::shift) return S_OK;
            if (input.kind == KeyKind::boundary) {
                // TSF does not deliver OnKeyDown after a FALSE test. Finish here,
                // synchronously, so the original native key acts exactly once.
                request_end(active_, true);
                return S_OK;
            }
            if (active_->composition) *eaten = TRUE;
            else if (input.kind == KeyKind::character) {
                const auto& map = input.caps ? tables_->caps : tables_->core;
                *eaten = input.character == tables_->numeral_prefix || tables_->punctuation_starts.contains(input.character) ||
                    map.contains(ethiopic::Text(1, input.character)) || needs_literal_case(input);
            }
            return S_OK;
        });
    }
    HRESULT STDMETHODCALLTYPE OnKeyDown(ITfContext* context, WPARAM key, LPARAM, BOOL* eaten) override {
        if (!eaten) return E_POINTER;
        *eaten = FALSE;
        const auto hr = guarded([&]() -> HRESULT {
            if (!manager_ || !context || !enabled(context)) return S_OK;
            attach(context);
            if (!active_) return S_OK;
            const auto input = current_key(key);
            if (input.kind == KeyKind::shift) return S_OK;
            if (input.kind == KeyKind::boundary) { request_end(active_, true); return S_OK; }
            const auto state = active_;
            const ComPtr<Service> self(this);
            const auto result = edit(state, TF_ES_SYNC | TF_ES_READWRITE,
                [self, state, input](TfEditCookie cookie) { return self->apply(state, cookie, input); });
            *eaten = result == S_OK;
            if (key < eaten_.size()) eaten_[key] = *eaten != FALSE;
            if (FAILED(result)) request_end(state, false);
            // A rejected edit leaves the original key available to the host.
            return S_OK;
        });
        return hr;
    }
    HRESULT STDMETHODCALLTYPE OnTestKeyUp(ITfContext*, WPARAM key, LPARAM, BOOL* eaten) override {
        if (!eaten) return E_POINTER;
        *eaten = key < eaten_.size() && eaten_[key];
        return guarded([&]() -> HRESULT { if (key == VK_CAPITAL && indicator_) indicator_->update((GetKeyState(VK_CAPITAL) & 1) != 0); return S_OK; });
    }
    HRESULT STDMETHODCALLTYPE OnKeyUp(ITfContext*, WPARAM key, LPARAM, BOOL* eaten) override {
        if (!eaten) return E_POINTER;
        *eaten = key < eaten_.size() && eaten_[key];
        if (key < eaten_.size()) eaten_[key] = false;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnPreservedKey(ITfContext*, REFGUID, BOOL* eaten) override { if (!eaten) return E_POINTER; *eaten = FALSE; return S_OK; }
    HRESULT STDMETHODCALLTYPE OnSetFocus(BOOL foreground) override { return guarded([&]() -> HRESULT { if (!foreground) request_end(active_, false); return S_OK; }); }
    HRESULT STDMETHODCALLTYPE OnSetThreadFocus() override { return guarded([&]() -> HRESULT { if (indicator_) indicator_->update((GetKeyState(VK_CAPITAL) & 1) != 0); return S_OK; }); }
    HRESULT STDMETHODCALLTYPE OnKillThreadFocus() override { return guarded([&]() -> HRESULT { request_end(active_, false); return S_OK; }); }
    HRESULT STDMETHODCALLTYPE OnInitDocumentMgr(ITfDocumentMgr*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnUninitDocumentMgr(ITfDocumentMgr* document) override {
        return guarded([&]() -> HRESULT {
            if (active_) { ComPtr<ITfDocumentMgr> owner; if (SUCCEEDED(active_->context->GetDocumentMgr(&owner)) && owner.Get() == document) detach(); }
            return S_OK;
        });
    }
    HRESULT STDMETHODCALLTYPE OnSetFocus(ITfDocumentMgr* document, ITfDocumentMgr*) override { return guarded([&] { return focus_document(document); }); }
    HRESULT STDMETHODCALLTYPE OnPushContext(ITfContext* context) override {
        return guarded([&]() -> HRESULT {
            ComPtr<ITfDocumentMgr> focused, owner;
            if (manager_ && context && SUCCEEDED(manager_->GetFocus(&focused)) && SUCCEEDED(context->GetDocumentMgr(&owner)) && focused.Get() == owner.Get()) attach(context);
            return S_OK;
        });
    }
    HRESULT STDMETHODCALLTYPE OnPopContext(ITfContext* context) override { return guarded([&]() -> HRESULT { if (active_ && active_->context.Get() == context) detach(); return S_OK; }); }
    HRESULT STDMETHODCALLTYPE OnEndEdit(ITfContext* context, TfEditCookie cookie, ITfEditRecord* record) override {
        return guarded([&]() -> HRESULT {
            if (editing_ || !active_ || active_->context.Get() != context || !active_->composition || active_->pending_end || !record) return S_OK;
            BOOL moved = FALSE;
            record->GetSelectionStatus(&moved);
            bool changed = false;
            ComPtr<IEnumTfRanges> updates;
            if (SUCCEEDED(record->GetTextAndPropertyUpdates(TF_GTP_INCL_TEXT, nullptr, 0, &updates)) && updates) {
                ComPtr<ITfRange> range; ULONG fetched = 0;
                changed = SUCCEEDED(updates->Next(1, &range, &fetched)) && fetched != 0;
            }
            if (changed || (moved && !caret_at_end(context, active_->composition.Get(), cookie))) request_end(active_, false);
            return S_OK;
        });
    }
    HRESULT STDMETHODCALLTYPE OnCompositionTerminated(TfEditCookie, ITfComposition* composition) override {
        if (active_ && active_->composition.Get() == composition) {
            active_->composition.Reset(); active_->pending_end = false; active_->engine = ethiopic::Engine(tables_);
        }
        return S_OK;
    }
private:
    bool enabled(ITfContext* context) const {
        TF_STATUS status{};
        return !secure_ && SUCCEEDED(context->GetStatus(&status)) && !(status.dwDynamicFlags & TF_SD_READONLY) &&
            !compartment_set(context, GUID_COMPARTMENT_KEYBOARD_DISABLED) && !compartment_set(context, GUID_COMPARTMENT_EMPTYCONTEXT);
    }
    HRESULT edit(const std::shared_ptr<ContextState>& state, DWORD flags, std::function<HRESULT(TfEditCookie)> action) {
        ComPtr<EditSession> session;
        session.Attach(new EditSession(std::move(action)));
        HRESULT result = E_FAIL;
        struct Guard { unsigned& count; explicit Guard(unsigned& value) : count(value) { ++count; } ~Guard() { --count; } } guard(editing_);
        const auto hr = state->context->RequestEditSession(client_, session.Get(), flags, &result);
        return FAILED(hr) ? hr : result;
    }
    HRESULT finish(const std::shared_ptr<ContextState>& state, TfEditCookie cookie) {
        state->engine = ethiopic::Engine(tables_);
        auto composition = state->composition;
        state->composition.Reset(); state->pending_end = false;
        if (!composition) return S_OK;
        const auto hr = composition->EndComposition(cookie);
        if (FAILED(hr)) { state->composition = composition; state->pending_end = false; }
        return hr;
    }
    void request_end(std::shared_ptr<ContextState> state, bool synchronous) {
        if (!state || !state->composition) return;
        state->engine = ethiopic::Engine(tables_);
        const auto expected = state->composition;
        const ComPtr<Service> self(this);
        const auto action = [self, state, expected](TfEditCookie cookie) -> HRESULT {
            // An old queued callback must never end a newer composition.
            return state->composition.Get() == expected.Get() ? self->finish(state, cookie) : S_OK;
        };
        if (synchronous && SUCCEEDED(edit(state, TF_ES_SYNC | TF_ES_READWRITE, action))) return;
        if (state->pending_end) return;
        state->pending_end = true;
        const auto hr = edit(state, TF_ES_ASYNC | TF_ES_READWRITE, action);
        if (FAILED(hr)) state->pending_end = false;
    }
    void detach() {
        if (!active_) return;
        const auto old = active_;
        request_end(old, true);
        if (old->sink_cookie != TF_INVALID_COOKIE) {
            ComPtr<ITfSource> source;
            if (SUCCEEDED(old->context.As(&source))) source->UnadviseSink(old->sink_cookie);
        }
        old->sink_cookie = TF_INVALID_COOKIE;
        active_.reset();
    }
    void attach(ITfContext* context) {
        if (active_ && active_->context.Get() == context) return;
        detach();
        if (!context) return;
        active_ = std::make_shared<ContextState>(context, tables_);
        ComPtr<ITfSource> source;
        if (FAILED(context->QueryInterface(IID_PPV_ARGS(&source))) ||
            FAILED(source->AdviseSink(IID_ITfTextEditSink, static_cast<ITfTextEditSink*>(this), &active_->sink_cookie))) active_.reset();
    }
    HRESULT focus_document(ITfDocumentMgr* document) {
        ComPtr<ITfContext> context;
        if (document) document->GetTop(&context);
        attach(context.Get()); return S_OK;
    }
    HRESULT apply(const std::shared_ptr<ContextState>& state, TfEditCookie cookie, const KeyInput& input) {
        if (state->pending_end || (state->composition && !caret_at_end(state->context.Get(), state->composition.Get(), cookie)) ||
            state->engine.state().caps != input.caps) {
            const auto hr = finish(state, cookie); if (FAILED(hr)) return hr;
        }
        state->engine.set_caps(input.caps);
        ComPtr<ITfRange> range;
        HRESULT hr = state->composition ? state->composition->GetRange(&range) : selection(state->context.Get(), cookie, range);
        if (FAILED(hr)) return hr;
        auto next = state->engine;
        auto result = input.kind == KeyKind::backspace ? next.backspace() : next.key_char(input.character, preceding(range.Get(), cookie));
        // Windows normally XORs Caps and Shift for literal Latin letters. Our
        // Caps layer must not change physical Shift, even for unmapped triggers.
        if (!result.handled && needs_literal_case(input)) {
            result.commit.push_back(input.character); result.handled = true;
        }
        if (!result.handled) { finish(state, cookie); return S_FALSE; }
        const auto output = utf16(result.commit + result.composition);
        const auto pending = utf16(result.composition);
        ComPtr<ITfContextComposition> compositions;
        hr = state->context.As(&compositions);
        if (FAILED(hr)) return hr;
        if (!state->composition) {
            hr = compositions->StartComposition(cookie, range.Get(), this, &state->composition);
            if (FAILED(hr) || !state->composition) return FAILED(hr) ? hr : E_FAIL;
        }
        hr = range->SetText(cookie, 0, output.data(), static_cast<LONG>(output.size()));
        if (FAILED(hr)) { finish(state, cookie); return hr; }
        // From this point the key has changed the document. Consume it even if
        // the host subsequently rejects a selection or composition operation.
        if (!result.commit.empty() || pending.empty()) {
            hr = finish(state, cookie);
            if (SUCCEEDED(hr) && !pending.empty()) {
                ComPtr<ITfRange> tail;
                hr = range->Clone(&tail);
                if (SUCCEEDED(hr)) hr = tail->Collapse(cookie, TF_ANCHOR_END);
                LONG shifted = 0;
                if (SUCCEEDED(hr)) hr = tail->ShiftStart(cookie, -static_cast<LONG>(pending.size()), &shifted, nullptr);
                if (SUCCEEDED(hr) && shifted != -static_cast<LONG>(pending.size())) hr = E_FAIL;
                if (SUCCEEDED(hr)) hr = compositions->StartComposition(cookie, tail.Get(), this, &state->composition);
                if (SUCCEEDED(hr) && !state->composition) hr = E_FAIL;
            }
        }
        if (SUCCEEDED(hr)) state->engine = std::move(next);
        else finish(state, cookie);
        ComPtr<ITfRange> caret;
        if (SUCCEEDED(range->Clone(&caret)) && SUCCEEDED(caret->Collapse(cookie, TF_ANCHOR_END))) {
            TF_SELECTION selected{caret.Get(), {TF_AE_NONE, FALSE}};
            if (FAILED(state->context->SetSelection(cookie, 1, &selected))) finish(state, cookie);
        } else finish(state, cookie);
        // The edit is already applied. UI failures must not replay the key.
        if (indicator_) guarded([&]() -> HRESULT { indicator_->update(input.caps, result.message); return S_OK; });
        return S_OK;
    }
    std::shared_ptr<const ethiopic::Tables> tables_;
    ComPtr<ITfThreadMgr> manager_;
    ComPtr<ITfKeystrokeMgr> keys_;
    ComPtr<ITfSource> source_;
    ComPtr<ITfLangBarItemMgr> bar_;
    ComPtr<Indicator> indicator_;
    std::shared_ptr<ContextState> active_;
    TfClientId client_ = TF_CLIENTID_NULL;
    DWORD manager_cookie_ = TF_INVALID_COOKIE, focus_cookie_ = TF_INVALID_COOKIE;
    bool keys_advised_ = false, indicator_added_ = false, secure_ = false;
    unsigned editing_ = 0;
    std::array<bool,256> eaten_{};
};
}

HRESULT create_service(REFIID iid, void** output) {
    if (!output) return E_POINTER;
    *output = nullptr;
    return guarded([&]() -> HRESULT {
        const auto resource = FindResourceW(module, MAKEINTRESOURCEW(101), RT_RCDATA);
        if (!resource) return HRESULT_FROM_WIN32(GetLastError());
        const auto handle = LoadResource(module, resource);
        const auto bytes = static_cast<const char*>(LockResource(handle));
        const auto size = SizeofResource(module, resource);
        if (!bytes || !size) return E_FAIL;
        const auto tables = ethiopic::parse_spec(std::string_view(bytes, size));
        ComPtr<Service> service;
        service.Attach(new Service(tables));
        return service->QueryInterface(iid, output);
    });
}
}
