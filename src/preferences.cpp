#include <foobar2000/SDK/foobar2000.h>
#include "settings.h"
#include "resource.h"
#include "ytpipe_api.h"
#include <memory>
#include <thread>

namespace {

static const GUID guid_preferences_yt = { 0x3d1b7c52, 0x60e4, 0x4a0b, { 0x9c, 0x27, 0x15, 0xd8, 0x4e, 0x72, 0xb6, 0x10 } };

constexpr UINT WM_TEST_DONE = WM_USER + 201; // lParam: std::string* error, empty if OK (receiver deletes)

struct SourceChoice {
    const char* source;
    const wchar_t* label;
};

// Only what normally works. Chromium-based browsers usually keep other programs away from their
// cookies, but can still be typed under <custom>.
constexpr SourceChoice kSources[] = {
    { "none", L"<none>" },
    { "firefox", L"Firefox" },
    { "file", L"Cookies file (cookies.txt)" },
    { "custom", L"<custom>" },
};

class preferences_yt : public preferences_page_instance {
public:
    explicit preferences_yt(preferences_page_callback::ptr callback) : m_callback(callback) {}

    void Create(HWND parent) {
        if (!CreateDialogParamW(core_api::get_my_instance(), MAKEINTRESOURCEW(IDD_PREFERENCES), parent, DialogProc, (LPARAM)this)) {
            throw exception_win32(GetLastError());
        }
    }

    t_uint32 get_state() override {
        t_uint32 state = preferences_state::resettable;
        if (m_hwnd && !(Read() == LoadSettings())) state |= preferences_state::changed;
        return state;
    }

    fb2k::hwnd_t get_wnd() override { return m_hwnd; }

    void apply() override {
        std::string error = Save(false);
        if (!error.empty()) popup_message::g_show(error.c_str(), "YouTube cookies");
    }

    void reset() override {
        Settings defaults;
        defaults.source = "none";
        Show(defaults);
        OnChanged();
    }

private:
    static INT_PTR CALLBACK DialogProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        auto* self = reinterpret_cast<preferences_yt*>(GetWindowLongPtrW(hwnd, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG:
            self = reinterpret_cast<preferences_yt*>(lp);
            SetWindowLongPtrW(hwnd, DWLP_USER, lp);
            self->m_hwnd = hwnd;
            self->m_self = self; // stay alive for as long as the window does
            self->OnInit();
            return FALSE; // leave the focus in the preferences tree
        case WM_COMMAND:
            if (self) self->OnCommand(LOWORD(wp), HIWORD(wp));
            return TRUE;
        case WM_TEST_DONE: {
            std::unique_ptr<std::string> error(reinterpret_cast<std::string*>(lp));
            if (self) self->OnTestDone(*error);
            return TRUE;
        }
        case WM_NCDESTROY:
            if (self) {
                SetWindowLongPtrW(hwnd, DWLP_USER, 0);
                self->m_hwnd = nullptr;
                service_ptr_t<preferences_yt> last = self->m_self;
                self->m_self.release(); // `last` may delete this object on return
            }
            return FALSE;
        }
        return FALSE;
    }

    void OnInit() {
        for (const auto& s : kSources) SendDlgItemMessageW(m_hwnd, IDC_COOKIE_SOURCE, CB_ADDSTRING, 0, (LPARAM)s.label);
        for (const wchar_t* t : { L"Add to the current playlist", L"Use a separate playlist (YouTube Search)" }) {
            SendDlgItemMessageW(m_hwnd, IDC_SEARCH_PLAY, CB_ADDSTRING, 0, (LPARAM)t);
        }
        Show(LoadSettings());
        m_ready = true;
    }

    void OnCommand(int id, int code) {
        if (id == IDC_COOKIE_SOURCE && code == CBN_SELCHANGE) {
            UpdateEnabled();
            OnChanged();
        } else if ((id == IDC_COOKIE_CUSTOM || id == IDC_COOKIE_FILE) && code == EN_CHANGE) {
            OnChanged();
        } else if ((id == IDC_SEARCH_PLAY && code == CBN_SELCHANGE) || (id == IDC_MARK_WATCHED && code == BN_CLICKED)) {
            OnChanged();
        } else if (id == IDC_COOKIE_BROWSE && code == BN_CLICKED) {
            pfc::string8 path = uGetDlgItemText(m_hwnd, IDC_COOKIE_FILE);
            if (uGetOpenFileName(m_hwnd, "Cookies files (*.txt)|*.txt|All files|*.*", 0, "txt", "Choose a cookies.txt file", nullptr, path, FALSE)) {
                uSetDlgItemText(m_hwnd, IDC_COOKIE_FILE, path);
            }
        } else if (id == IDC_COOKIE_TEST && code == BN_CLICKED) {
            Test();
        }
    }

    void Test() {
        if (m_testing) return;
        std::string error = Save(true);
        OnChanged();
        if (error.empty() && LoadSettings().source == "none") {
            error = "Choose Firefox or a cookies file first.";
        }
        if (!error.empty()) {
            OnTestDone(error);
            return;
        }
        // The button keeps the focus, so it isn't disabled; its text says what is going on.
        m_testing = true;
        SetDlgItemTextW(m_hwnd, IDC_COOKIE_TEST, L"Testing...");
        std::thread([hwnd = m_hwnd] {
            char text[1024] = {0};
            bool ok = ytpipe_check_cookies(text, sizeof(text)) != 0;
            auto result = std::make_unique<std::string>(ok ? "" : text[0] ? std::string(text) + "." : "Unknown error.");
            if (PostMessageW(hwnd, WM_TEST_DONE, 0, (LPARAM)result.get())) result.release();
        }).detach();
    }

    void OnTestDone(const std::string& error) {
        m_testing = false;
        SetDlgItemTextW(m_hwnd, IDC_COOKIE_TEST, L"&Save and test cookies");
        // A message box, because screen readers read it out by themselves.
        if (error.empty()) {
            uMessageBox(m_hwnd, "The cookies work. You are signed in to YouTube.", "YouTube cookies", MB_OK | MB_ICONINFORMATION);
        } else {
            uMessageBox(m_hwnd, error.c_str(), "YouTube cookies", MB_OK | MB_ICONWARNING);
        }
    }

    // Saves the choices and hands them to ytpipe_core.
    // Without `renew`, a working login is kept if only other settings changed.
    std::string Save(bool renew) {
        const Settings now = Read(), old = LoadSettings();
        if (!(now == old)) SaveSettings(now);
        if (!renew && now.source == old.source && now.custom == old.custom && now.file == old.file) return {};
        return ApplySettings();
    }

    Settings Read() const {
        Settings s;
        LRESULT sel = SendDlgItemMessageW(m_hwnd, IDC_COOKIE_SOURCE, CB_GETCURSEL, 0, 0);
        s.source = sel >= 0 && sel < (LRESULT)std::size(kSources) ? kSources[sel].source : "none";
        s.custom = uGetDlgItemText(m_hwnd, IDC_COOKIE_CUSTOM).c_str();
        s.file = uGetDlgItemText(m_hwnd, IDC_COOKIE_FILE).c_str();
        s.mark_watched = IsDlgButtonChecked(m_hwnd, IDC_MARK_WATCHED) == BST_CHECKED;
        s.search_separate = SendDlgItemMessageW(m_hwnd, IDC_SEARCH_PLAY, CB_GETCURSEL, 0, 0) == 1;
        return s;
    }

    void Show(const Settings& s) {
        int sel = 0;
        for (int i = 0; i < (int)std::size(kSources); ++i) {
            if (s.source == kSources[i].source) sel = i;
        }
        SendDlgItemMessageW(m_hwnd, IDC_COOKIE_SOURCE, CB_SETCURSEL, sel, 0);
        uSetDlgItemText(m_hwnd, IDC_COOKIE_CUSTOM, s.custom.c_str());
        uSetDlgItemText(m_hwnd, IDC_COOKIE_FILE, s.file.c_str());
        CheckDlgButton(m_hwnd, IDC_MARK_WATCHED, s.mark_watched ? BST_CHECKED : BST_UNCHECKED);
        SendDlgItemMessageW(m_hwnd, IDC_SEARCH_PLAY, CB_SETCURSEL, s.search_separate ? 1 : 0, 0);
        UpdateEnabled();
    }

    void UpdateEnabled() {
        const std::string source = Read().source;
        for (int id : { IDC_COOKIE_CUSTOM_LABEL, IDC_COOKIE_CUSTOM }) {
            EnableWindow(GetDlgItem(m_hwnd, id), source == "custom");
        }
        EnableWindow(GetDlgItem(m_hwnd, IDC_MARK_WATCHED), source != "none");
        for (int id : { IDC_COOKIE_FILE_LABEL, IDC_COOKIE_FILE, IDC_COOKIE_BROWSE }) {
            EnableWindow(GetDlgItem(m_hwnd, id), source == "file");
        }
    }

    void OnChanged() {
        if (m_ready) m_callback->on_state_changed();
    }

    HWND m_hwnd = nullptr;
    bool m_ready = false;
    bool m_testing = false;
    preferences_page_callback::ptr m_callback;
    service_ptr_t<preferences_yt> m_self;
};

class preferences_page_yt : public preferences_page_v3 {
public:
    const char* get_name() override { return "YouTube"; }
    GUID get_guid() override { return guid_preferences_yt; }
    GUID get_parent_guid() override { return guid_tools; }

    preferences_page_instance::ptr instantiate(fb2k::hwnd_t parent, preferences_page_callback::ptr callback) override {
        service_ptr_t<preferences_yt> page = new service_impl_t<preferences_yt>(callback);
        page->Create(parent);
        return page;
    }
};
static preferences_page_factory_t<preferences_page_yt> g_preferences_page_yt_factory;

} // namespace
