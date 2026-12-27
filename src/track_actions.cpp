// Things to do with a YouTube track in a playlist or while it plays: the context menu, and
// adding songs to the YouTube history.
#include <foobar2000/SDK/foobar2000.h>
#include "settings.h"
#include "yt_path.h"
#include "ytpipe_api.h"
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>

namespace {

static const GUID guid_yt_context_group = { 0x3d1b7c52, 0x60e4, 0x4a0b, { 0x9c, 0x27, 0x15, 0xd8, 0x4e, 0x72, 0xb6, 0x20 } };
static const GUID guid_yt_copy_url = { 0x3d1b7c52, 0x60e4, 0x4a0b, { 0x9c, 0x27, 0x15, 0xd8, 0x4e, 0x72, 0xb6, 0x21 } };
static const GUID guid_yt_copy_url_time = { 0x3d1b7c52, 0x60e4, 0x4a0b, { 0x9c, 0x27, 0x15, 0xd8, 0x4e, 0x72, 0xb6, 0x22 } };

static contextmenu_group_popup_factory g_yt_context_group(guid_yt_context_group, contextmenu_groups::root, "YouTube");

pfc::string8 VideoUrl(const char* id) {
    return PFC_string_formatter() << "https://www.youtube.com/watch?v=" << id;
}

bool IsNowPlaying(const metadb_handle_ptr& track) {
    metadb_handle_ptr playing;
    return playback_control::get()->get_now_playing(playing) && playing == track;
}

class contextmenu_yt : public contextmenu_item_simple {
public:
    enum { cmd_copy_url, cmd_copy_url_time, cmd_total };

    unsigned get_num_items() override { return cmd_total; }
    GUID get_parent() override { return guid_yt_context_group; }

    void get_item_name(unsigned index, pfc::string_base& out) override {
        out = index == cmd_copy_url ? "Copy YouTube URL" : "Copy YouTube URL at current time";
    }

    GUID get_item_guid(unsigned index) override {
        return index == cmd_copy_url ? guid_yt_copy_url : guid_yt_copy_url_time;
    }

    bool get_item_description(unsigned index, pfc::string_base& out) override {
        out = index == cmd_copy_url ? "Copies the YouTube links of the selected tracks, one per line."
                                    : "Copies a YouTube link that starts where the track is playing now.";
        return true;
    }

    // Leaves the commands out of the menu where they can't do anything.
    bool context_get_display(unsigned index, metadb_handle_list_cref tracks, pfc::string_base& out, unsigned&, const GUID&) override {
        char id[64];
        if (index == cmd_copy_url_time) {
            if (tracks.get_count() != 1 || !GetYouTubeId(tracks[0]->get_path(), id) || !IsNowPlaying(tracks[0])) return false;
        } else {
            bool any = false;
            for (t_size i = 0; i < tracks.get_count() && !any; ++i) any = GetYouTubeId(tracks[i]->get_path(), id);
            if (!any) return false;
        }
        get_item_name(index, out);
        return true;
    }

    void context_command(unsigned index, metadb_handle_list_cref tracks, const GUID&) override {
        pfc::string8 text;
        char id[64];
        if (index == cmd_copy_url_time) {
            // A keyboard shortcut can get here with any selection.
            if (tracks.get_count() != 1 || !GetYouTubeId(tracks[0]->get_path(), id) || !IsNowPlaying(tracks[0])) return;
            text = VideoUrl(id);
            auto seconds = static_cast<t_uint64>((std::max)(0.0, playback_control::get()->playback_get_position()));
            if (seconds > 0) text << "&t=" << seconds << "s";
        } else {
            for (t_size i = 0; i < tracks.get_count(); ++i) {
                if (!GetYouTubeId(tracks[i]->get_path(), id)) continue;
                if (!text.is_empty()) text << "\r\n";
                text << VideoUrl(id);
            }
        }
        if (!text.is_empty()) uSetClipboardString(text);
    }
};
static contextmenu_item_factory_t<contextmenu_yt> g_contextmenu_yt_factory;

struct Report {
    std::string id;
    uint32_t play_id;
    double from, to;
    bool stopped;
};

// Sends reports to YouTube one after another, so that playback never waits for them.
class report_sender {
public:
    void Send(Report r) {
        std::lock_guard<std::mutex> lock(m_mutex);
        // Not worth keeping many, e.g. while offline.
        if (m_stopping || m_queue.size() >= 20) return;
        m_queue.push_back(std::move(r));
        if (!m_running) {
            m_running = true;
            std::thread([this] { Run(); }).detach();
        }
    }

    // When foobar2000 closes: gives the last position a moment to get out.
    void Finish() {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_stopping = true;
        m_idle.wait_for(lock, std::chrono::seconds(3), [this] { return !m_running; });
    }

private:
    void Run() {
        std::unique_lock<std::mutex> lock(m_mutex);
        while (!m_queue.empty()) {
            Report r = std::move(m_queue.front());
            m_queue.pop_front();
            lock.unlock();
            char error[512] = {0};
            const bool ok = ytpipe_report_playback(r.id.c_str(), r.play_id, r.from, r.to, r.stopped, error, sizeof(error)) != 0;
            lock.lock();
            // Once per playback is enough.
            if (!ok && !m_stopping && m_failed_play != r.play_id) {
                m_failed_play = r.play_id;
                console::print((PFC_string_formatter() << "[foo_ytpipe] Could not report " << r.id.c_str() << " to your YouTube history: " << error).c_str());
            }
        }
        m_running = false;
        m_idle.notify_all();
    }

    std::mutex m_mutex;
    std::condition_variable m_idle;
    std::deque<Report> m_queue;
    bool m_running = false;
    bool m_stopping = false;
    uint32_t m_failed_play = 0;
};

// Never destroyed: its thread may outlive the static objects.
report_sender& Sender() {
    static auto* sender = new report_sender();
    return *sender;
}

class initquit_reports : public initquit {
public:
    void on_quit() override { Sender().Finish(); }
};
static initquit_factory_t<initquit_reports> g_initquit_reports_factory;

// Adds songs to the YouTube history once they have been listened to for a while, and keeps the
// position up to date from then on.
class watched_reporter : public play_callback_static {
public:
    unsigned get_flags() override {
        return flag_on_playback_new_track | flag_on_playback_stop | flag_on_playback_time | flag_on_playback_seek | flag_on_playback_pause;
    }

    void on_playback_new_track(metadb_handle_ptr track) override {
        End();
        char id[64];
        if (!GetYouTubeId(track->get_path(), id)) return;
        m_id = id;
        ++m_play_id;
        m_length = track->get_length();
        // Half of it for songs shorter than a minute.
        m_needed = m_length > 0 ? (std::min)(30, (std::max)(1, static_cast<int>(m_length / 2))) : 30;
        m_heard = m_unsent = 0;
        m_open = false;
        m_from = m_position = 0;
    }

    void on_playback_stop(play_control::t_stop_reason) override { End(); }

    // Comes once per second played, so jumping ahead doesn't count as listening.
    void on_playback_time(double position) override {
        if (m_id.empty()) return;
        m_position = position;
        ++m_heard;
        if (++m_unsent >= 60 || m_heard == m_needed) Flush(false);
    }

    void on_playback_seek(double position) override {
        Flush(false);
        m_from = m_position = position;
    }

    void on_playback_pause(bool paused) override {
        if (paused) Flush(true);
    }

    void on_playback_starting(play_control::t_track_command, bool) override {}
    void on_playback_edited(metadb_handle_ptr) override {}
    void on_playback_dynamic_info(const file_info&) override {}
    void on_playback_dynamic_info_track(const file_info&) override {}
    void on_volume_change(float) override {}

private:
    void End() {
        // The last call for the time comes up to a second before the end.
        if (!m_id.empty() && m_length > 0 && m_position > m_length - 3) m_position = m_length;
        Flush(true);
        m_id.clear();
    }

    // Reports what was heard since the last report. YouTube only reliably saves the position when
    // told that the playback stopped there; after a pause it goes on as a new one.
    void Flush(bool stopped) {
        if (m_id.empty() || m_heard < m_needed) return;
        const bool something_new = m_position > m_from;
        if (!something_new && !(stopped && m_open)) return;
        const Settings s = LoadSettings();
        if (s.mark_watched && s.source != "none") Sender().Send({ m_id, m_play_id, m_from, m_position, stopped });
        m_open = !stopped;
        if (stopped) ++m_play_id;
        m_from = m_position;
        m_unsent = 0;
    }

    std::string m_id;
    uint32_t m_play_id = 0;
    int m_heard = 0, m_needed = 30, m_unsent = 0;
    bool m_open = false; // reported, but not yet as stopped
    double m_length = 0, m_from = 0, m_position = 0;
};
static play_callback_static_factory_t<watched_reporter> g_watched_reporter_factory;

} // namespace
