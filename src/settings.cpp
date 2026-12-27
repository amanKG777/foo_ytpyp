#include <foobar2000/SDK/foobar2000.h>
#include "settings.h"
#include "ytpipe_api.h"

namespace {

static const GUID guid_cfg_cookie_source = { 0x3d1b7c52, 0x60e4, 0x4a0b, { 0x9c, 0x27, 0x15, 0xd8, 0x4e, 0x72, 0xb6, 0x01 } };
static const GUID guid_cfg_cookie_custom = { 0x3d1b7c52, 0x60e4, 0x4a0b, { 0x9c, 0x27, 0x15, 0xd8, 0x4e, 0x72, 0xb6, 0x02 } };
static const GUID guid_cfg_cookie_file = { 0x3d1b7c52, 0x60e4, 0x4a0b, { 0x9c, 0x27, 0x15, 0xd8, 0x4e, 0x72, 0xb6, 0x03 } };
static const GUID guid_cfg_mark_watched = { 0x3d1b7c52, 0x60e4, 0x4a0b, { 0x9c, 0x27, 0x15, 0xd8, 0x4e, 0x72, 0xb6, 0x05 } };
static const GUID guid_cfg_search_separate = { 0x3d1b7c52, 0x60e4, 0x4a0b, { 0x9c, 0x27, 0x15, 0xd8, 0x4e, 0x72, 0xb6, 0x06 } };

cfg_var_modern::cfg_string cfg_cookie_source(guid_cfg_cookie_source, "none");
cfg_var_modern::cfg_string cfg_cookie_custom(guid_cfg_cookie_custom, "");
cfg_var_modern::cfg_string cfg_cookie_file(guid_cfg_cookie_file, "");
cfg_var_modern::cfg_bool cfg_mark_watched(guid_cfg_mark_watched, false);
cfg_var_modern::cfg_bool cfg_search_separate(guid_cfg_search_separate, false);

class initquit_cookies : public initquit {
public:
    void on_init() override {
        pfc::string8 dir;
        if (filesystem::g_get_native_path(core_api::pathInProfile("foo_ytpipe"), dir)) {
            ytpipe_set_cache_dir(dir.c_str());
        }
        std::string error = ApplySettings();
        if (!error.empty()) {
            console::print((PFC_string_formatter() << "[foo_ytpipe] Cookies are not used: " << error.c_str()).c_str());
        }
    }
    void on_quit() override {}
};
static initquit_factory_t<initquit_cookies> g_initquit_cookies_factory;

} // namespace

Settings LoadSettings() {
    Settings s;
    s.source = cfg_cookie_source.get().c_str();
    s.custom = cfg_cookie_custom.get().c_str();
    s.file = cfg_cookie_file.get().c_str();
    s.mark_watched = cfg_mark_watched.get();
    s.search_separate = cfg_search_separate.get();
    return s;
}

void SaveSettings(const Settings& s) {
    cfg_cookie_source.set(s.source.c_str());
    cfg_cookie_custom.set(s.custom.c_str());
    cfg_cookie_file.set(s.file.c_str());
    cfg_mark_watched.set(s.mark_watched);
    cfg_search_separate.set(s.search_separate);
}

std::string ApplySettings() {
    const Settings s = LoadSettings();
    if (s.source.empty() || s.source == "none") {
        ytpipe_clear_cookies();
        return {};
    }
    if (s.source == "file") {
        return ytpipe_set_cookies_file(s.file.c_str()) ? "" : "No cookies file is selected.";
    }
    char error[512] = {0};
    const std::string& spec = s.source == "custom" ? s.custom : s.source;
    if (s.source == "custom" && spec.find_first_not_of(" \t") == std::string::npos) {
        ytpipe_clear_cookies();
        return "No custom browser is entered. Type for example firefox:my_profile.";
    }
    if (ytpipe_set_cookies_from_browser(spec.c_str(), error, sizeof(error))) return {};
    return std::string(error) + ".";
}
