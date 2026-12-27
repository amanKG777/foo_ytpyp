# Changelog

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
