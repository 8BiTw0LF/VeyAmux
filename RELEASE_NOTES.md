## VeyAmux-V.2.7.2

### Fixes
- **Capture card: the sound no longer falls behind the picture in long sessions.** A card's clock and your speakers' clock
  are never exactly alike. When the card's was the faster one, its sound piled up and came later and later until VeyAmux
  was restarted. VeyAmux now catches up all the time, too gently to hear, and after a long stop (such as a suspended
  computer) it skips the old sound at once. Thanks to @xeropk for reporting it and finding where to look (issue #8).
- **Bluetooth speakers and headphones with a capture card:** VeyAmux could take their normal delay for a backlog and throw sound
  away. It no longer does.
- **Frame generation at a camera cut:** when a game or film jumps to another scene, VeyAmux's frame generation shows the new
  scene at once. Before, one frame could be a blend of both.

### New
- **New start music for the Code theme:** drums and a dark atmosphere, without the synthesizer that took over.

New backgrounds and music in every theme came in
[2.7.1](https://github.com/8BiTw0LF/VeyAmux/releases/tag/VeyAmux-V.2.7.1), and smoother frame generation, LSFG 4.0 and safer netplay
in [2.7](https://github.com/8BiTw0LF/VeyAmux/releases/tag/VeyAmux-V.2.7). If you host netplay games and still use 2.6 or
2.6.1, please update: 2.7 closed a security hole there.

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
