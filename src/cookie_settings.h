#pragma once
#include <string>

// Where the YouTube login comes from. Only this choice is saved, never the cookies.
struct CookieSettings {
    std::string source;  // "none", "custom", "file" or a browser name such as "firefox"
    std::string custom;  // browser:profile, used when source is "custom"
    std::string file;    // cookies.txt path, used when source is "file"

    bool operator==(const CookieSettings&) const = default;
};

CookieSettings LoadCookieSettings();
void SaveCookieSettings(const CookieSettings& settings);

// Hands the saved settings to ytpipe_core. Returns an error message, or an empty string.
std::string ApplyCookieSettings();
