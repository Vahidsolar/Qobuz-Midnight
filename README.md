# Qobuz Midnight · Lyrics Art

By **Vahid Shabani** · [@Vahidsolar](https://github.com/Vahidsolar)

A resizable Rainmeter player for Qobuz Desktop on Windows. Keep the album cover visible while you follow synchronized lyrics, switch layouts, and control playback.

## Download v1.6.1

**[① Download v1.6 · Required player and plugin](https://github.com/Vahidsolar/Qobuz-Midnight/raw/refs/heads/main/Qobuz-BigSur-1.6.rmskin)**  
**[② Download v1.6.1 · Lyrics Art](https://github.com/Vahidsolar/Qobuz-Midnight/raw/refs/heads/main/Qobuz-BigSur-1.6.1-Lyrics-Art.rmskin)**

Already using v1.6? **[Download Lyrics Art only](https://github.com/Vahidsolar/Qobuz-Midnight/raw/refs/heads/main/Qobuz-BigSur-1.6.1-Lyrics-Art.rmskin)** and skip to step 3.

[Installation guide](#install) · [Controls](#controls) · [Earlier versions](#earlier-versions)

If a link opens the file page, choose **Download raw file**.

## Screenshots

| Player | Lyrics Art |
| :---: | :---: |
| ![Portrait player showing Reaching for Telos by DVNE](screenshots/player.png) | ![Portrait view with album art above the lyrics](screenshots/lyrics.png) |
| ![Wide player with album art and timeline](screenshots/wide-player.png) | ![Wide view with lyrics beside the album cover](screenshots/wide-lyrics.png) |

## Install

1. Install [Rainmeter 4.5 or newer](https://www.rainmeter.net/) on Windows 10 or 11. Open [Qobuz Desktop](https://www.qobuz.com/apps) and start a track.
2. Double-click [Qobuz-BigSur-1.6.rmskin](https://github.com/Vahidsolar/Qobuz-Midnight/raw/refs/heads/main/Qobuz-BigSur-1.6.rmskin). Keep the skin and **QobuzFlex** plugin selected, then click **Install**.
3. Double-click [Qobuz-BigSur-1.6.1-Lyrics-Art.rmskin](https://github.com/Vahidsolar/Qobuz-Midnight/raw/refs/heads/main/Qobuz-BigSur-1.6.1-Lyrics-Art.rmskin) and click **Install**. Keep v1.6 installed because Lyrics Art uses its plugin.
4. If two widgets appear, unload the original **Qobuz Midnight** skin. In **Manage Rainmeter**, select **Qobuz Midnight Lyrics Art → Adaptive.ini → Load**.
5. Click **Lyrics**. The cover appears above the lyrics in tall layouts and beside them in wide layouts.

## Controls

| Action | Control |
| --- | --- |
| Show lyrics or return to the player | Click **Lyrics** |
| Resize the adaptive player | Drag the lower-right corner |
| Change layout | Right-click the background and select a layout |
| Seek within a track | Click or drag the timeline in player view |
| Scroll untimed lyrics | Use the mouse wheel over the lyrics |
| Open Qobuz | Click the album cover |

## Troubleshooting

- **No track information** — Confirm Qobuz Desktop is playing. If Rainmeter reports a missing QobuzFlex plugin, reinstall v1.6 with the plugin selected.
- **No synchronized lyrics** — Some tracks have plain lyrics or no matching lyrics. With lyrics open, the plugin sends track metadata to [LRCLIB](https://lrclib.net/) to find a match.
- **Return to v1.6** — Unload Lyrics Art and load **Qobuz Midnight → Adaptive.ini**.

## Earlier versions

[Original v1.0](https://github.com/Vahidsolar/Qobuz-Midnight/raw/refs/heads/main/Qobuz-Midnight.rmskin) · [v1.1](https://github.com/Vahidsolar/Qobuz-Midnight/raw/refs/heads/main/Qobuz-Midnight-1.1.rmskin)

These installers share the original skin folder with v1.6. Back up any custom settings before installing an older version.

## Version history

| Version | Build |
| --- | --- |
| 1.6.1 | Lyrics Art with a dimmed cover background and responsive cover placement |
| 1.6 | Adaptive resizing and six layouts |
| 1.1 | Early Midnight revision |
| 1.0 | Original Midnight player |

## Source and credits

The [plugin source](src/plugin) includes a build script for Visual Studio 2022 Community with C++ and the Windows SDK. Run `build.cmd x64` or `build.cmd x86` and rename the resulting QobuzSession DLL to `QobuzFlex.dll`. The [Rainmeter skins](src/skins) include the base and Lyrics Art layouts.

Independent project by Vahid Shabani. The interface draws on BigSur 26 by Xyrfo and fediaFedia. Lyrics are provided by LRCLIB. Qobuz, Rainmeter, the album artwork and lyrics belong to their respective owners. This project is unaffiliated with Qobuz.

