#pragma once
#include <string>

struct Settings {
    // Where the YouTube login comes from. Only this choice is saved, never the cookies.
    std::string source;  // "none", "custom", "file" or a browser name such as "firefox"
    std::string custom;  // browser:profile, used when source is "custom"
    std::string file;    // cookies.txt path, used when source is "file"

    bool mark_watched = false;    // add played songs to the YouTube watch history (needs a login)
    bool search_separate = false; // play search results in a playlist of their own

    bool operator==(const Settings&) const = default;
};

Settings LoadSettings();
void SaveSettings(const Settings& settings);

// Hands the saved login settings to ytpipe_core. Returns an error message, or an empty string.
std::string ApplySettings();
