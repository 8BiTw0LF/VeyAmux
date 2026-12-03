## VeyAmux-V.2.5

### VeyAmux's own frame generation replaces AMD FSR 3.1.6 frame generation

VeyAmux now makes its own in-between frames, and they are the default. Free, any Vulkan graphics card, nothing needed
from the game: the motion is found from the captured pictures alone. **2×, 3× or 4×** (30 → 60 / 90 / 120 fps,
60 → 120 / 180 / 240 fps), lowered by itself to what your screen can show. You find it under *Frame generation* →
*VeyAmux*, with *Frames per real frame* (2× / 3× / 4×), *Lock the HUD* and *Even out frame pacing*.

**Why FSR 3.1.6 frame generation was removed** (VeyAmux's benchmark, Radeon RX 9070 XT, 4K capture card):

| 4K, game at 30 fps | GPU per generated frame | Capture → screen | Jitter |
|---|---|---|---|
| AMD FSR 3.1.6 2× | 7.07 ms | 26.8 ms | 3.39 ms |
| **VeyAmux 2×** | **2.86 ms** | **22.5 ms** | **2.38 ms** |
| VeyAmux 3× | 3.71 ms | 23.3 ms | 2.72 ms |
| VeyAmux 4× | 4.57 ms | 24.2 ms | 2.74 ms |

- **2.5× less GPU time** and **4.3 ms less delay** than FSR 3.1.6, with steadier frame times. Even 4× costs less than
  FSR's 2×.
- With a 4K **60 fps** game, FSR 3.1.6 needed 9.2 ms per generated frame, more than the 8.3 ms a frame has at 120 fps:
  it could not keep up. VeyAmux needs about 3 ms.
- **Sharper in-between frames:** on 60 fps recordings of three games (every second frame left out and made by each
  method, then compared with the real one), VeyAmux is ahead in five of six clips (PSNR, dB):

| | Racing | Third-person shooter | Dark 2D game |
|---|---|---|---|
| AMD FSR 3.1.6 | 31.52 / 32.15 | 25.51 / 31.12 | 57.84 / **52.37** |
| **VeyAmux** | **32.06 / 32.47** | **26.77 / 31.57** | **58.11** / 52.05 |

  In the sixth clip FSR's lead comes from the still parts of the picture, where its frames are softer than the real
  ones; VeyAmux keeps the detail.

**If you used *AMD FSR 3.1.6 2×*,** VeyAmux 2× is chosen for you. Lossless Scaling (Fixed 2× / 3×, your own copy) is
unchanged, and FSR 3.1.6 upscaling and TAA stay.

### Also new
- The fps line shows the frame generation in use, e.g. *→ 120 fps (VeyAmux 4×)*.
- The pause for games that are already as fast as the screen counts the game's own frame rate (a 30 fps game on a
  60 Hz capture card is 30), so 3× and 4× no longer pause themselves on fast screens.
- Steam library artwork: the frame generation line now reads "VeyAmux 2× to 4× or Lossless Scaling".

Everything new in 2.4 (PlayStation over the internet, streaming services, moving start screens) is in the
[2.4 release notes](https://github.com/8BiTw0LF/VeyAmux/releases/tag/VeyAmux-V.2.4), and the Steam Deck installer and
new Vice start screen in the [2.4.2 release notes](https://github.com/8BiTw0LF/VeyAmux/releases/tag/VeyAmux-V.2.4.2).

### Download
Already on 1.6 or newer? VeyAmux offers the update by itself (on the start screen and under *System*). Otherwise,
download `VeyAmux-x86_64.AppImage` below, make it executable (`chmod +x`) and run it. On a Steam Deck or Steam
Machine, `VeyAmux-Installer.desktop` (below) installs it and adds it to Steam.

VeyAmux includes no emulators, BIOS files or games: the emulators are your RetroArch's or libretro's own builds, under
their own licences. Lossless Scaling frame generation still needs your own copy of Lossless Scaling (Steam) and
lsfg-vk. FSR 4 is AMD's (MIT); the add-on is an unofficial build and not from AMD. VeyAmux's frame generation uses
AMD FidelityFX optical flow (MIT); it is not made or endorsed by AMD. The GeForce NOW add-on is built from OpenNOW's
sources, and ungoogled-chromium is its own project's official build: neither is part of the AppImage. Widevine is
never included. GeForce NOW is NVIDIA's, Xbox Cloud Gaming is Microsoft's, Remote Play is Sony's, and Netflix, Prime
Video, Disney+ and HBO Max belong to their companies; VeyAmux is not made or endorsed by any of them.
