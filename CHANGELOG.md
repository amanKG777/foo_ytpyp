# Changelog

## 0.3 (unreleased)

### Added

- **Copy YouTube links** from a playlist: right-click (or press the menu key on) a track and open **YouTube**. **Copy YouTube URL** works on several tracks at once. **Copy YouTube URL at current time** is there for the track that is playing.
- **Sort and filter searches.** Sort by relevance, newest first or most viewed, and choose when videos were uploaded: today, this week, this month or this year.
- **Play from search without changing your playlist.** In **Preferences > Tools > YouTube**, set **When playing from search** to **Use a separate playlist**. Each video then replaces the one before in a playlist called "YouTube Search".
- **Mark songs as watched on YouTube**, so that they aren't recommended to you again. Your position is saved too, so you can continue long videos on your phone. (YouTube doesn't keep positions for short and music videos.) Off by default, and needs your browser's cookies. It links every song you play to your account.

Thanks to Nikola Jović for these ideas.

## 0.2 (2026-12-27)

### Added

- **Age-restricted videos.** foo_ytpyp can now play them with your own YouTube login. Set it up in **Preferences > Tools > YouTube**, by choosing Firefox or a cookies.txt file, then press **Save and test cookies**.
- **Private playlists**, including your Liked videos and Watch later, with the same login.
- **32-bit foobar2000** is now supported. The same component file works in both editions.
- When a video can't be played, foobar2000 now shows the reason YouTube gave.

### Fixed

- Songs that failed to start or stopped partway because YouTube rejected their link. The plugin now asks again as a new visitor, tries up to five new links, and no longer uses links that only work for the first part of a song.

### Good to know

- Normal songs are as fast as before and stay anonymous. The login is only used when YouTube refuses to play something without it.
- Your cookies are never saved by the plugin, and are only sent to YouTube.
- Chrome, Edge, Brave and similar browsers usually don't let other programs read their cookies. Use a cookies.txt file with those.
- YouTube may restrict accounts that are used heavily by other programs. If that worries you, use a separate account.

## 0.1 (2026-11-24)

- First release, for 64-bit foobar2000.
