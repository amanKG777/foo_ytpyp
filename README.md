# foo_ytpyp: YouTube for foobar2000

foo_ytpyp lets you search YouTube and play it straight from foobar2000, the same way you'd play a file on your own disk. You can play single videos, whole playlists, mixes and every upload from a channel. Seeking is instant, and you don't need yt-dlp, Python, Node.js or a browser.

It's built for screen reader users by a screen reader user. Every window works from the keyboard and reads properly in NVDA.

It runs on **foobar2000 v2.0 or later**, both the 64-bit and the 32-bit edition. The same component file works in either.

---

## What you can do with it

### Search YouTube without leaving foobar2000

Open **File > YouTube > Search YouTube...**, type what you're looking for and press Enter.

- Search for **videos**, **playlists** or **channels** using the Type box next to the search field.
- Results are read as "1. Song title by Channel (3:45)", so you hear what matters first.
- Press Enter on a result to play it, or use **Add to Playlist** to queue it up for later.
- **Sort by** relevance, newest first or most viewed, and use **Uploaded** to see only videos from today, this week, this month or this year. (YouTube itself no longer sorts by date, so foo_ytpyp puts "newest first" together from several searches. It gives one longer list, without Load More.)
- Prefer to keep your playlist as it is? In **Preferences > Tools > YouTube**, set **When playing from search** to **Use a separate playlist**.
- Got to the end of the list? **Load More** fetches the next page, and focus jumps to the first new result.
- Pick a playlist or channel result and all of its videos get added.

### Paste any YouTube link

Open **File > YouTube > Add YouTube URL or ID...** and paste a link. Almost anything works:

- Normal video links: `youtube.com/watch?v=...`, `youtu.be/...`, Shorts, live streams, embeds, YouTube Music, mobile links, and links with extra stuff like `&t=30s` or `?si=...`
- Playlists: `youtube.com/playlist?list=...`, including YouTube Music albums and playlists
- Mixes (the auto-generated "Mix - ..." playlists)
- Channels: `youtube.com/@handle`, `/channel/UC...`, `/c/...` or `/user/...`, which load that channel's uploads
- Just the 11-character video ID on its own

You can paste several links at once, separated by spaces. Press Enter to play right away, or choose **Add to Playlist**.

Single videos go into your current playlist. Each playlist or channel gets its own new foobar2000 playlist, named after it. Big playlists load in the background, so you can close the window and they'll still show up. Titles, artists and lengths come in with the list, so you don't get a wall of `youtube://` addresses.

### Play it like a local file

- **Instant seeking.** Jump anywhere in a track and it starts playing from there within a second, even in hour-long mixes.
- **Best audio available.** It picks the highest-quality audio YouTube offers for each video (usually Opus around 160 kbps, or AAC) and plays it through foobar2000's own decoders. Your DSPs, ReplayGain, output settings and visualisations all work as usual.
- **Original language first.** On videos with AI-dubbed audio tracks, you get the original voice, not a dub.
- **Survives long pauses.** YouTube stream links expire after a few hours. If you pause for ages or your PC sleeps, the plugin quietly gets a fresh link and carries on from where you were.
- **Shrugs off network hiccups.** A dropped connection mid-song gets retried instead of cutting the track short.
- **Proper track info.** Title, channel (as the artist), length and codec show up in foobar2000. Each track also gets `youtube_id` and `url` tags, so you can always find your way back to the video.

### Copy links and mark songs as watched

- Open the context menu of a YouTube track and choose **YouTube > Copy YouTube URL**. With several tracks selected you get one link per line. For the track that is playing there's also **Copy YouTube URL at current time**.
- If you've set up cookies (see below), **Mark songs as watched on YouTube** in **Preferences > Tools > YouTube** adds each song to your YouTube history after 30 seconds of listening, so it isn't recommended to you again. It also saves how far you got, so you can continue a long video on your phone (YouTube doesn't keep positions for short and music videos). It's off by default.

### Age-restricted videos and private playlists

YouTube only gives these to a signed-in account, so foo_ytpyp can borrow the login of your browser:

1. Sign in to YouTube in your browser. For age-restricted videos the account has to be old enough, and in some countries its age must be verified.
2. In foobar2000, open **Preferences > Tools > YouTube**.
3. Under **Cookies from**, choose **Firefox**. For any other browser, choose **Cookies file (cookies.txt)** and pick a file exported with a browser extension.
4. Press **Save and test cookies** to find out whether it works.

- Chrome, Edge, Brave and similar browsers usually don't let other programs read their cookies. That's why they aren't in the list.
- To use a particular Firefox profile, choose **\<custom\>** and type `browser:profile`, for example `firefox:my_profile`.
- Export cookies.txt from a private window and then close that window, or YouTube will soon replace those cookies. The file is as good as your password, so keep it to yourself.
- Your **Liked videos** and **Watch later** lists (`youtube.com/playlist?list=LL` and `list=WL`) can be added too.

**Everything else stays as fast as before.** Songs are always tried without cookies first, and the login is only used when YouTube refuses. Those videos start a little slower. The plugin asks YouTube for no ad in front of them; if there is one anyway, YouTube holds the audio back for the length of the ad (or until it could be skipped).

After you set up cookies, the plugin prepares YouTube's player script in the background. That takes about 10 seconds, and is only repeated when YouTube releases a new one.

YouTube may restrict accounts that are used heavily by other programs. If that worries you, use a separate account.

### Coming from foo_youtube?

Your old playlists keep working. foo_youtube saved tracks as `fy+https://www.youtube.com/watch?v=...`, and foo_ytpyp recognises those and plays them. Uninstall foo_youtube, install this, and your playlists stay as they are.

---

## How it works

All the talking to YouTube is done by **`ytpipe_core`**, a small Rust library that lives in its own repository, [lib_YTPYP](https://github.com/amanKG777/lib_YTPYP), and is pulled in here as a git submodule. See its README for how it gets stream links without yt-dlp, how streaming and seeking work, and the trade-offs involved.

This repository is the foobar2000 part, **`foo_ytpipe`**, written in C++. It plugs the library into foobar2000 as an input (so `youtube://` tracks play like files) and provides the menu items and the two accessible windows.

---

## Privacy

- You don't have to sign in, and the plugin never asks for your password.
- Using your browser's cookies is optional and off by default. Only cookies for youtube.com are used, they are kept in memory only, and they are sent only to YouTube itself (www.youtube.com, and s.youtube.com if you mark songs as watched). The plugin saves your choice of browser or file, never the cookies.
- It only talks to YouTube's own servers (youtube.com, youtubei.googleapis.com and googlevideo.com). There is no server of ours in between, and no tracking.
- Without cookies, YouTube sees an anonymous app session, nothing tied to you. With cookies, it sees your account for the videos and playlists that needed them. If you turn on **Mark songs as watched**, it also sees every song you play.

Without cookies, **age-restricted videos don't play** (see [above](#age-restricted-videos-and-private-playlists)). Videos that only show a "this may be inappropriate" warning play fine.

---

## Heads up: this can break

YouTube changes its internal workings often and without warning, so this plugin might stop working at any time. When that happens we'll most likely fix it. That's said in good faith, not a promise. If something stops playing, check the foobar2000 console (**View > Console**) for lines starting with `[foo_ytpipe]` and include them when you report it.

---

## Installing

1. Download `foo_ytpyp-<version>.fb2k-component` from the [latest release](https://github.com/amanKG777/foo_ytpyp/releases/latest).
2. Double-click it. Or, in foobar2000, go to **Preferences > Components > Install...** and pick the file.
3. Restart foobar2000 when it asks.
4. You'll find everything under **File > YouTube**:
   - **Search YouTube...**
   - **Add YouTube URL or ID...**

Tip: you can give either menu item a keyboard shortcut in **Preferences > Keyboard Shortcuts**.

### Keyboard reference

- **Enter** in the search box searches. On a result, Enter plays it. On a button, Enter presses it.
- **Tab** and **Shift+Tab** move between controls.
- **Alt + underlined letter** jumps straight to a control: Q for Query, T for Type, O for Sort by, U for Uploaded, R for Results, M for Load More, P for Play, A for Add, C for Close.
- **Escape** closes the window.

---

## Building it yourself

### You'll need

- Visual Studio 2022 17.5 or newer (or just the Build Tools), with the "Desktop development with C++" workload
- CMake 3.24 or newer
- The Rust toolchain for `x86_64-pc-windows-msvc`, plus `i686-pc-windows-msvc` for the 32-bit build (`rustup target add i686-pc-windows-msvc`)

### Steps

Clone the repo with submodules:

```powershell
git clone --recurse-submodules https://github.com/amanKG777/foo_ytpyp.git
cd foo_ytpyp
```

If you already cloned without `--recurse-submodules`, fetch them first:

```powershell
git submodule update --init --recursive
```

Then build:

```powershell
cmake -B build -A x64
cmake --build build --config Release
```

This builds the Rust library with cargo, builds the component, and packages it. You'll find `build\Release\foo_ytpyp.fb2k-component` ready to install (and `foo_ytpipe.dll` next to it). That package is 64-bit only.

For 32-bit foobar2000, build into a second folder:

```powershell
cmake -B build32 -A Win32
cmake --build build32 --config Release
```

To make one package that works in both editions (what releases should ship), build both, then:

```powershell
cmake -DX86_DLL=build32/Release/foo_ytpipe.dll -DX64_DLL=build/Release/foo_ytpipe.dll -DOUT=foo_ytpyp.fb2k-component -P cmake/package_universal.cmake
```

This puts the 32-bit DLL at the root of the package and the 64-bit one in an `x64` folder, which is how foobar2000 picks the right one.

For the Rust library's own tests, see the [lib_YTPYP README](https://github.com/amanKG777/lib_YTPYP).

### Where things are

- `src/input_yt.cpp` is the foobar2000 input and the streaming "file".
- `src/ui_dialog.cpp` contains the Search and Add URL windows.
- `src/menu.cpp` adds the File > YouTube menu.
- `src/preferences.cpp` and `src/preferences.rc` are the preferences page, and `src/settings.cpp` its saved settings.
- `src/track_actions.cpp` has the context menu and marks songs as watched.
- `src/ytpipe_api.h` is the C interface to the Rust library.
- `ytpipe_core/` is the [lib_YTPYP](https://github.com/amanKG777/lib_YTPYP) submodule (the Rust core).
- `foosdk/` is the [foosdk](https://github.com/hyperblast/foosdk) submodule: the foobar2000 SDK with a CMake build.
- `CMakeLists.txt` ties it all together. `cmake/` holds the cargo wrapper and the universal packaging script.

---

## Credits

The idea of talking to YouTube's app API directly, instead of shelling out to yt-dlp, comes from [**FukeX**](https://github.com/amankg777/fukex), and the approach to YouTube's app clients follows ideas from **NewPipe**.

---

## License

foo_ytpyp is free and open-source software, released under the **MIT License**. You are free to use, copy, modify and redistribute it, including in commercial projects, as long as the copyright notice and license text are kept. See [`LICENSE`](LICENSE) for the full text.

Copyright © 2026 Aman Kumar Gupta.

### Third-party components

foo_ytpyp is built with code from other projects, pulled in as git submodules, which keep their own licenses:

| Component | License | Where |
|---|---|---|
| [lib_YTPYP](https://github.com/amanKG777/lib_YTPYP) (`ytpipe_core`) | MIT | [`ytpipe_core/LICENSE`](https://github.com/amanKG777/lib_YTPYP/blob/main/LICENSE) |
| QuickJS-ng and yt-dlp's solver (ejs), inside lib_YTPYP | MIT; Unlicense, MIT and ISC | [`ytpipe_core/vendor`](https://github.com/amanKG777/lib_YTPYP/tree/main/vendor) |
| [foosdk](https://github.com/hyperblast/foosdk) (CMake build of the foobar2000 SDK) | MIT | [`foosdk/LICENSE`](https://github.com/hyperblast/foosdk/blob/master/LICENSE) |
| foobar2000 SDK, including pfc | BSD-3-Clause style / zlib | [`foosdk/sdk/sdk-license.txt`](https://github.com/hyperblast/foosdk/blob/master/sdk/sdk-license.txt) |

foo_ytpyp is not affiliated with or endorsed by YouTube, Google or the foobar2000 project.
