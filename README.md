# Wallpaper Slideshow

A slideshow of a folder of images, animations and videos drawn over the KDE Plasma
wallpaper, without changing it. Requires Plasma 6.7+ on Wayland.

It draws on Wayland layer-shell surfaces on the bottom layer, above the desktop and
below all windows. The real wallpaper and desktop icons come back when it exits or is
hidden from the tray.

## Build

With the Fedora packages below (other distributions need their equivalents):

```sh
sudo dnf install gcc-c++ cmake ninja-build extra-cmake-modules \
  qt6-qtbase-devel qt6-qtdeclarative-devel layer-shell-qt-devel mpvqt-devel libpng-devel \
  kf6-kconfig-devel kf6-kcoreaddons-devel kf6-kdbusaddons-devel kf6-kglobalaccel-devel \
  kf6-kio-devel kf6-knotifications-devel kf6-kstatusnotifieritem-devel kf6-kirigami-devel \
  qt6-qtimageformats
cmake -S . -B build -G Ninja -DCMAKE_INSTALL_PREFIX=~/.local
cmake --build build
ctest --test-dir build
cmake --install build
```

## Use

Run `kde-wallpaper-slideshow` and add one or more folders. Their files are pooled into
one shuffled playlist; overlapping folders are fine. Closing the settings window keeps
the app in the tray. Left-click the tray icon to show the window again. The tray menu
has Play/Pause, Hide/Show, Settings and Exit.

The General tab holds app-wide options. By default one "All screens" tab configures
every monitor and they all show the same item. With "Use separate settings for each
screen", every monitor gets its own tab with its own folders, timing, scaling,
playlist and controls, and plays independently. A monitor's settings start as a copy of
the "All screens" ones.

Under **Video**, enable **Play random sections of long videos** to start at a
random point when a video exceeds its allotted time. With Smart duration on,
a five-minute video and a two-minute maximum give a start between 0:00 and 3:00.
With Smart duration off, the slideshow timer sets the section length. Short videos
play normally. Previous returns to the last section chosen for that video during
this session. Mirrored screens share a start, and independent profiles choose
separately. The option defaults to off and applies on the next selection.

The Power section of the General tab can keep the computer from sleeping, and the screen
from turning off or locking, while a slideshow plays. Optionally this also holds while the
slideshow is paused but a video keeps playing (when "Freeze animations and videos while
paused" is off), or while it is paused on an image. Sleep you start yourself, or closing the lid, still works. It can also pause or hide the slideshow when the screen locks or the
computer goes to sleep.

The Tray Icon section of the General tab sets what clicking and double-clicking the
tray icon do: open or close settings (the default for a click), play, pause, play or
pause, previous, next, start or end of the playlist, shuffle, rescan folders, show or
hide, mute or unmute, or turn preventing lock and sleep on or off. Previous, next, start and end act
on the primary screen; the others on every screen. When a double-click action is set,
a single click waits the system's double-click interval before it acts.

The Filename section of each tab can show the current file's name in the top right
corner, all the time or only when the pointer comes near it, with a choice of margins,
font, text size, fill and border colors and a drop shadow. In the hover mode, that corner takes
clicks instead of the desktop.

The playlist follows the system color scheme, or can be set to Breeze Light or Dark in
its tab, for example to match a dark panel while the rest of the desktop is light.

Typing in the playlist's search box limits playback, prev/next included, to the
matching files until the search is cleared. The `.*` button next to it makes the search a
case-insensitive regular expression; an invalid one is shown in red and ignored. The speaker
button at the end of the row mutes or unmutes that tab's videos.

Settings can be saved to and loaded from a JSON file in the Settings File section.
Export All on the General tab saves every setting, including the tabs of screens that
aren't connected, and Import there restores them. Each screen's tab has its own Export
and Import: importing a file there applies it to that screen only, using the profile in
the file for that screen, else its only profile, else its "All screens" one. Imported
settings are saved like ones changed in the window. Entries that are unknown or of the
wrong type are left out, and numbers are clamped to their allowed range. Enum settings
(`scaleMode`, `playlistCorner`, `playlistTheme`, `playlistDoubleClick`,
`playlistSearchScope`, `trayClick`, `trayDoubleClick`) are stored as the index of the choice.

- Settings are in `~/.config/kde-wallpaper-slideshowrc` (`[General]` and one
  `[Profile <name>]` group per tab).
- Runtime state (current item, pause, hidden) is in
  `~/.local/state/kde-wallpaper-slideshowstaterc`.
- The file index of each tab is cached in `~/.cache/kde-wallpaper-slideshow/`.

Global shortcuts (next, previous, play/pause, hide/show) are registered without keys.
Assign them in System Settings › Shortcuts.

Remote control over D-Bus:

```sh
busctl --user call io.github.kde-wallpaper-slideshow /Slideshow \
  io.github.kdewallpaperslideshow.Slideshow next
```

Methods: `next`, `previous`, `first`, `last`, `togglePause`, `toggleHidden`,
`jumpTo(n)`, `showSettings`, `quit`.

## Updates

A copy built as above updates itself. Ten minutes after it starts, and then once a day,
it looks for a newer `vX.Y.Z` release tag in this repository. When the release has a
prebuilt binary for this distribution and architecture (`fedora45-x86_64`, for now), it
downloads it, checks its checksum, makes sure it starts and loads its interface here,
installs it over the copy and restarts the app. Otherwise it builds the tag from source the
way the running copy was built, in the same toolbox container if any, runs the tests and
installs that. Right after a tag is pushed its binary is still being built, so for six hours
the updater waits for it rather than building from source.

The update runs in the `kde-wallpaper-slideshow-update` user unit; see its log with
`journalctl --user -u kde-wallpaper-slideshow-update`. To check by hand, run
`kde-wallpaper-slideshow-update --check` from the install's libexec folder
(`~/.local/lib64/libexec` on Fedora), or leave out `--check` to update.

"Update automatically to new releases" on the General tab turns this off. Packages
should configure with `-DAUTO_UPDATE=OFF`, which leaves out the updater and the setting.

## Releasing

Set the new version in `project()` in `CMakeLists.txt`, commit, then tag that commit
`vX.Y.Z` with the same version and push the tag. The Release workflow checks the two match,
builds and tests on Fedora 45, and publishes a GitHub release with the binary and its
`SHA256SUMS`. A tag that doesn't match fails CI, and the updater refuses to install it.

## AI Disclosure

> [!WARNING]
> This project was implemented by Claude Code; I provided only the functional and
> performance requirements. You are responsible for any code or binaries you run, so
> don't run code you don't trust.
