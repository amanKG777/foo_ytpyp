#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ytpipe_search_callback_t)(
    const char* id,
    const char* title,
    const char* channel,
    const char* duration_str,
    int duration_sec,
    void* user_data
);

int ytpipe_extract_video_id(
    const char* input,
    char* out_id,
    size_t out_max
);

int ytpipe_get_video_info(
    const char* video_id,
    char* out_title,
    size_t out_title_max,
    char* out_channel,
    size_t out_channel_max,
    int* out_duration_seconds,
    char* out_stream_url,
    size_t out_url_max
);

int ytpipe_get_video_info_ex(
    const char* video_id,
    char* out_title,
    size_t out_title_max,
    char* out_channel,
    size_t out_channel_max,
    int* out_duration_seconds,
    char* out_stream_url,
    size_t out_url_max,
    char* out_mime_type,
    size_t out_mime_max
);

/* Writes why the last ytpipe_get_video_info(_ex) call on this thread failed. */
void ytpipe_last_error(char* out, size_t out_max);

/* The functions below set up a YouTube login. It is only used for videos and playlists YouTube
   refuses to give without one; everything else stays anonymous. */

/* Where to keep the prepared player script between runs. Call before setting cookies. */
void ytpipe_set_cache_dir(const char* dir);

/* spec is yt-dlp's BROWSER[:PROFILE][::CONTAINER], e.g. "firefox:my_profile".
   Returns 0 if it is not valid (see out_error). The cookies are read when first needed. */
int ytpipe_set_cookies_from_browser(const char* spec, char* out_error, size_t out_error_max);

/* path of a cookies.txt file in Netscape format */
int ytpipe_set_cookies_file(const char* path);

void ytpipe_clear_cookies(void);

/* Signs in to find out whether the cookies work. Blocks. Returns 1, or 0 with a reason. */
int ytpipe_check_cookies(char* out_error, size_t out_error_max);

/* Tells YouTube that the signed-in user listened from from_sec to to_sec: adds the video to their
   history, and YouTube offers to continue from to_sec. All calls about one playback use the same
   play_id, and stopped (!= 0) ends it. Blocks. Returns 1, or 0 with a reason. */
int ytpipe_report_playback(
    const char* video_id,
    uint32_t play_id,
    double from_sec,
    double to_sec,
    int stopped,
    char* out_error,
    size_t out_error_max
);

void ytpipe_invalidate_video(const char* video_id);

#define YTPIPE_FETCH_EXPIRED (-2)

int64_t ytpipe_fetch_range(
    const char* stream_url,
    uint64_t start_byte,
    uint64_t end_byte,
    uint8_t* out_buf,
    size_t buf_capacity,
    uint64_t* out_total_size
);

int ytpipe_search(
    const char* query,
    int max_results,
    ytpipe_search_callback_t callback,
    void* user_data
);

#define YTPIPE_KIND_VIDEO 1
#define YTPIPE_KIND_PLAYLIST 2
#define YTPIPE_KIND_CHANNEL 3

/* info: duration text (video), "N videos" (playlist) or subscriber text (channel). */
typedef void (*ytpipe_item_callback_t)(
    int kind,
    const char* id,
    const char* title,
    const char* channel,
    const char* info,
    int duration_sec,
    void* user_data
);

/* One page of search results. Pass NULL/"" continuation for page 1, then the token written to
   out_continuation for the next page (empty when there are no more). Returns count or -1. */
int ytpipe_search_page(
    const char* query,
    int kind,
    const char* continuation,
    ytpipe_item_callback_t callback,
    void* user_data,
    char* out_continuation,
    size_t out_continuation_max
);

#define YTPIPE_SORT_RELEVANCE 0
#define YTPIPE_SORT_NEWEST 1 /* one larger page, no continuation */
#define YTPIPE_SORT_VIEWS 2

#define YTPIPE_UPLOADED_ANY_TIME 0
#define YTPIPE_UPLOADED_TODAY 1
#define YTPIPE_UPLOADED_THIS_WEEK 2
#define YTPIPE_UPLOADED_THIS_MONTH 3
#define YTPIPE_UPLOADED_THIS_YEAR 4

/* ytpipe_search_page with a sort order and an upload date. Both only apply to videos. */
int ytpipe_search_page_ex(
    const char* query,
    int kind,
    int sort,
    int uploaded,
    const char* continuation,
    ytpipe_item_callback_t callback,
    void* user_data,
    char* out_continuation,
    size_t out_continuation_max
);

/* 0 = not YouTube, 1 = video, 2 = playlist/mix, 3 = channel */
int ytpipe_classify_url(const char* input);

/* Expands a video/playlist/mix/channel link into videos. Returns count or -1 (see out_error). */
int ytpipe_expand_url(
    const char* input,
    int max_items,
    ytpipe_item_callback_t callback,
    void* user_data,
    char* out_title,
    size_t out_title_max,
    char* out_error,
    size_t out_error_max
);

#ifdef __cplusplus
}
#endif
