#pragma once
#include <string.h>
#include "ytpipe_api.h"

// Whether a foobar2000 path is a YouTube video this component plays, and which one.
inline bool GetYouTubeId(const char* path, char (&id)[64]) {
    if (!path) return false;
    if (_strnicmp(path, "youtube://", 10) == 0 || _strnicmp(path, "yt://", 5) == 0) {
        return ytpipe_extract_video_id(path, id, sizeof(id)) != 0;
    }
    // Entries left in playlists by the foo_youtube component ("fy+https://www.youtube.com/watch?v=...")
    if (_strnicmp(path, "fy+", 3) == 0) path += 3;
    // Only http(s) URLs pointing at YouTube pages, never googlevideo stream URLs.
    if (_strnicmp(path, "http://", 7) != 0 && _strnicmp(path, "https://", 8) != 0) return false;
    static const char* const patterns[] = {
        "youtube.com/watch", "youtu.be/", "youtube.com/shorts/",
        "youtube.com/embed/", "youtube.com/live/", "youtube-nocookie.com/embed/",
    };
    for (const char* pat : patterns) {
        if (strstr(path, pat)) return ytpipe_extract_video_id(path, id, sizeof(id)) != 0;
    }
    return false;
}
