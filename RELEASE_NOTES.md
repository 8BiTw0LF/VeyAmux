## VeyAmux-V.2.6.1

### New
- **Protected areas for frame generation** (*Frame generation → Protected areas*): draw up to four rectangles on the
  picture, or add a corner or a bottom strip with one tap. VeyAmux's frame generation leaves them alone, so a
  minimap, health bars, a speedometer or subtitles show the real frame there and never warp or ghost, also where
  *Lock the HUD* does not catch them. ([#5](https://github.com/8BiTw0LF/VeyAmux/issues/5))
- **The screen stays on while something plays:** a capture card, Remote Play, a game or a film that is not paused no
  longer lets the desktop blank the screen, lock it or go to sleep, even when you only use a controller. Through the
  desktop portal (KDE, GNOME and others) and systemd-logind; *System → Keep the screen on while something plays*
  turns it off. ([#6](https://github.com/8BiTw0LF/VeyAmux/issues/6))

### Fixes
- **Native Wayland:** the AppImage now carries Qt's Wayland plugins (xdg-shell, the EGL buffer integration and the
  window decorations). Without them a native Wayland window never appeared, only the sound (HDR output uses native
  Wayland). XWayland stays the default; `VEYAMUX_WAYLAND=1` asks for native Wayland. A failed graphics test at start
  no longer shows up in the desktop's crash reporter, and a hand-edited graphics choice is read sensibly or tested
  again. ([#4](https://github.com/8BiTw0LF/VeyAmux/issues/4))

Everything new in 2.6 (light guns, netplay, save slots, five Retro TV looks, microphone, webcam and more) is in the
[2.6 release notes](https://github.com/8BiTw0LF/VeyAmux/releases/tag/VeyAmux-V.2.6).

### Download
Already on 1.6 or newer? VeyAmux offers the update by itself (on the start screen and under *System*). Otherwise,
download `VeyAmux-x86_64.AppImage` below, make it executable (`chmod +x`) and run it. On a Steam Deck or Steam
Machine, `VeyAmux-Installer.desktop` (below) installs it and adds it to Steam.

VeyAmux includes no emulators, BIOS files or games: the emulators are your RetroArch's or libretro's own builds, under
their own licences. Lossless Scaling frame generation still needs your own copy of Lossless Scaling (Steam) and
lsfg-vk. RNNoise is Xiph's (BSD-3-Clause), and the Retro TV looks are ported from libretro's slang-shaders. FSR 4 is AMD's (MIT); the add-on is an unofficial build and not from AMD. MihawkGen is by Mihawk (GPL-3.0-or-later). VeyAmux's frame generation uses
AMD FidelityFX optical flow (MIT); it is not made or endorsed by AMD. The GeForce NOW add-on is built from OpenNOW's
sources, and ungoogled-chromium is its own project's official build: neither is part of the AppImage. Widevine is
never included. GeForce NOW is NVIDIA's, Xbox Cloud Gaming is Microsoft's, Remote Play is Sony's, and Netflix, Prime
Video, Disney+ and HBO Max belong to their companies; VeyAmux is not made or endorsed by any of them.
