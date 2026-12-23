## VeyAmux-V.2.7

> **If you host netplay games: please update.** In 2.6 and 2.6.1, while you waited as host, someone else who could reach
> your computer could skip the check, get your save state and take player 2's place. 2.7 closes this.

### New
- **Every theme has its own start screen:** neon signs in Vice, a terminal in Code, banners over the fire in Inferno and
  game cartridges in Retro. The text now reads on every background, and everything fits in a small window.
- **LSFG 4.0 with Lossless Scaling**, through lsfg-vk 2.1. VeyAmux installs it, or updates the lsfg-vk 2.0 in your home
  folder with one button (*Frame generation*); a package is updated with your package manager. Choose the model
  yourself: *Auto*, *LSFG 4.0* or *LSFG 3.1* (the lowest GPU use at 2×, and the only one with performance mode).
  In Steam, Lossless Scaling has to be on its `lsfg-vk` branch.
- **Fixed 4×** with Lossless Scaling (a 30 fps game at 120 fps), and **Auto**, which picks 2×, 3× or 4× from the game's
  frame rate and your screen.
- **Motion detail** for Lossless Scaling: 50, 75 or 100 %, or by your screen's size and the game's rate. Higher follows
  small and fast things more exactly and uses more of the graphics card.
- **HDR with Lossless Scaling:** lsfg-vk 2.1 is told when VeyAmux sends HDR10 or scRGB to the screen.
- **PS5 Remote Play with a DualSense:** its touchpad works with two fingers and the click, and no longer moves the
  desktop's pointer. Haptics also work on PipeWire setups that name the controller's output differently. Thanks to
  [@bnp800](https://github.com/bnp800) ([#7](https://github.com/8BiTw0LF/VeyAmux/pull/7)).

### Fixes
- **VeyAmux's own frame generation runs much more evenly.** Its frames reached the screen in clumps (measured in a
  recording of a 30 fps game at 4×), and some were lost. They are now shown one per screen refresh when they fill the
  screen (30 fps × 4 on 120 Hz), the way lsfg-vk does it, and otherwise by a precise clock that counts in the GPU's time.
  VSync is on for this (VeyAmux starts with it when frame generation is on); `VEYAMUX_VSYNC=0` turns it off.
- **VeyAmux's own frame generation: clean picture edges when the camera turns.** What comes into the picture was not in
  the frame before, and its motion was guessed: the ground in the corners looked torn in the in-between frames. It now
  moves with its surroundings (2×, 3× and 4×; FSR 3.1 frame generation gains too).
- **Much less ghosting and judder with Lossless Scaling, at 2×, 3× and 4×.** A loading ring on a hidden page, the hidden
  bars and HDR output made VeyAmux draw its window all the time, and lsfg-vk took every one of those frames for a new
  picture: many in-between frames were made from copies. The window is now drawn once per new picture, and menus
  wait for the next one. It also saves some GPU work while anything plays.
- **Netplay:** see above. A connection that says nothing no longer keeps the real player out either.
- A video file is opened again after the restart that turns Lossless Scaling on or off.
- The menu and power buttons on the Retro start screen were almost invisible.
- 65 messages, most of them in GeForce NOW, were only in English and Danish. They are now in all 8 languages.
- Moonlight always checks that it is talking to the PC you paired, and a Plex or Jellyfin sign-in is only ever sent to
  its own server.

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
