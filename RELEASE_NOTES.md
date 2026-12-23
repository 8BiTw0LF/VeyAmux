## VeyAmux-V.2.7.1

> **If you host netplay games and still use 2.6 or 2.6.1: please update.** 2.7 closed a hole where someone else could take
> player 2's place and get your save state.

### New
- **New moving backgrounds in all four themes**, drawn with real light and reflections:
  - **Vice:** a neon street on a rainy night. A full moon behind drifting clouds, palms in the wind, and signs mirrored in
    the flooded road, with rings from the drops.
  - **Code:** two walls of falling katakana and figures over a mirroring floor.
  - **Inferno:** a vaulted hall with bowls of fire and a river of lava.
  - **Retro:** the top of a beige console, with air vents, buttons and a power LED.
- **The start music plays in the theme's own style.** "Nexus 3" is the original in Vice, cyberpunk in Code, an orchestra in
  Inferno and an 8-bit and 16-bit chiptune in Retro. Change the theme, and the tune goes on from where it is.
- The backgrounds draw at 1080p at most and lower their own resolution on a slow graphics card. They stop as soon as
  anything plays, and *System* turns off both the background and the music.

### Fixes
- The texts at the bottom of the start screen are easier to read over the backgrounds.

Everything new in 2.7 (smoother frame generation, LSFG 4.0 and 4× with Lossless Scaling, safer netplay and more) is in the
[2.7 release notes](https://github.com/8BiTw0LF/VeyAmux/releases/tag/VeyAmux-V.2.7).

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
