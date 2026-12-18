#include "os_hook.hpp"
#include <iostream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <cwchar>
#include <optional>
#include <string>

namespace {
// Only use the selected classic Notepad field.
HWND focused_editor() {
    HWND top = GetForegroundWindow();
    wchar_t name[64]{};
    if (!top || !GetClassNameW(top, name, 64) || _wcsicmp(name, L"Notepad")) return nullptr;
    GUITHREADINFO info{};
    info.cbSize = sizeof(info);
    if (!GetGUIThreadInfo(GetWindowThreadProcessId(top, nullptr), &info)) return nullptr;
    HWND edit = info.hwndFocus;
    if (!edit || !IsChild(top, edit) || !GetClassNameW(edit, name, 64) || _wcsicmp(name, L"Edit")) return nullptr;
    if ((GetWindowLongPtrW(edit, GWL_STYLE) & (ES_PASSWORD | ES_READONLY)) ||
        SendMessageW(edit, EM_GETPASSWORDCHAR, 0, 0)) return nullptr;
    return edit;
}

std::optional<std::wstring> end_snapshot(HWND edit) {
    if (!edit || focused_editor() != edit) return {};
    const LRESULT length = SendMessageW(edit, WM_GETTEXTLENGTH, 0, 0);
    // Use EM_GETSEL only below 65535 UTF-16 units.
    if (length < 0 || length > 16384) return {};
    const LRESULT selection = SendMessageW(edit, EM_GETSEL, 0, 0);
    if (LOWORD(selection) != length || HIWORD(selection) != length) return {};
    std::wstring text(static_cast<std::size_t>(length) + 1, L'\0');
    if (SendMessageW(edit, WM_GETTEXT, text.size(), reinterpret_cast<LPARAM>(text.data())) != length) return {};
    text.resize(static_cast<std::size_t>(length));
    return text;
}

std::string utf8(const std::wstring& text) {
    if (text.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    std::string result(n, '\0');
    if (n) WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), result.data(), n, nullptr, nullptr);
    return result;
}
std::wstring wide(const std::string& text) {
    if (text.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(n, L'\0');
    if (n) MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), result.data(), n);
    return result;
}

bool replace_end(HWND edit, const std::wstring& expected, std::size_t begin, const std::wstring& value) {
    if (end_snapshot(edit) != std::optional<std::wstring>(expected)) return false;
    SendMessageW(edit, EM_SETSEL, begin, expected.size());
    SendMessageW(edit, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(value.c_str()));
    return end_snapshot(edit) == std::optional<std::wstring>(expected.substr(0, begin) + value);
}

class Session {
    HWND target_ = nullptr;
    std::wstring last_, undo_text_;
    std::size_t start_ = 0, undo_start_ = 0;
    bool can_undo_ = false;
    layoutfix::LayoutFixEngine engine_;
public:
    void stop() { target_ = nullptr; last_.clear(); undo_text_.clear(); can_undo_ = false; engine_.reset_context(); }
    void bind() {
        stop();
        HWND target = focused_editor();
        auto text = end_snapshot(target);
        if (!text) { std::cout << "Select a classic Notepad Edit field with the caret at the end.\n"; return; }
        target_ = target; last_ = *text; start_ = last_.size();
        std::cout << "Attached to this Notepad field. Type a new word and a space.\n";
    }
    void undo() {
        if (can_undo_) replace_end(target_, last_, undo_start_, undo_text_);
        stop();
    }
    void tick() {
        if (!target_) return;
        auto text = end_snapshot(target_);
        if (!text) { stop(); return; }
        if (*text == last_) return;
        can_undo_ = false;
        if (text->size() <= last_.size() || text->compare(0, last_.size(), last_) != 0) { stop(); return; }
        last_ = *text;
        // Process new complete words and leave partial words alone.
        if (last_.find_last_of(L" \t\r\n") != last_.size() - 1) return;
        std::wstring original = last_.substr(start_);
        auto input = utf8(original);
        if (input.empty()) { stop(); return; }
        std::string output;
        engine_.process_line(input, output);
        if (input != output) {
            auto fixed = wide(output);
            if (fixed.empty() || !replace_end(target_, last_, start_, fixed)) { stop(); return; }
            undo_start_ = start_; undo_text_ = original; can_undo_ = true;
            last_.replace(start_, std::wstring::npos, fixed);
        }
        start_ = last_.size();
    }
};
}
#endif

namespace layoutfix {
GlobalKeyboardHook::GlobalKeyboardHook(LayoutFixEngine& engine) : engine_(engine) {}
GlobalKeyboardHook::~GlobalKeyboardHook() = default;
void GlobalKeyboardHook::run() {
#ifdef _WIN32
    // Replace text using the selected edit control.
    const UINT keys[] = {VK_F7, VK_F8, VK_F9, VK_F10};
    int registered = 0;
    for (; registered < 4; ++registered)
        if (!RegisterHotKey(nullptr, registered + 1, MOD_NOREPEAT, keys[registered])) break;
    UINT_PTR timer = registered == 4 ? SetTimer(nullptr, 0, 100, nullptr) : 0;
    if (timer) {
        std::cout << "Classic Notepad: F7 attach, F8 undo and detach, F9 detach, F10 exit.\n";
        Session session;
        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            if (msg.message == WM_TIMER && msg.wParam == timer) session.tick();
            if (msg.message != WM_HOTKEY) continue;
            if (msg.wParam == 1) session.bind();
            if (msg.wParam == 2) session.undo();
            if (msg.wParam == 3) session.stop();
            if (msg.wParam == 4) break;
        }
        KillTimer(nullptr, timer);
    } else std::cerr << "Cannot start the optional editor session. Use --demo.\n";
    while (registered) UnregisterHotKey(nullptr, registered--);
#else
    std::cout << "The optional Notepad session requires Windows. Use --demo for the terminal.\n";
#endif
}
}
