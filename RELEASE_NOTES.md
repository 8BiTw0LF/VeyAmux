## VeyAmux-V.2.6

### Light guns
- **Arcade:** FinalBurn Neo's gun games (175 romsets: Operation Wolf, Point Blank, Time Crisis, The House of the Dead,
  Virtua Cop, ...). Players 1 and 2 become light guns.
- **Consoles:** the NES Zapper, Super Scope and Justifier (SNES), Menacer and Justifier (Mega Drive / Mega-CD), Light
  Phaser (Master System), GunCon and Justifier (PlayStation) and the Saturn's Virtua Gun, picked by themselves for
  about 90 known gun games when the emulator offers that gun.
- **Guns:** any PC light gun that works as a mouse (Retro Shooter, Sinden, GUN4IR, AimTrak) or the mouse itself. Two
  guns are read from their own devices when `/dev/input` is readable (the `input` group); the gun fired first is
  player 1. The **Sinden** gun gets its white border (*Sinden border*, off by default: 1 / 2 / 3 % of the screen) and
  its joystick mode works too.
- **Light gun games** on the Games page lists them by itself.

### Netplay
Play a retro game with a friend over the network (*Netplay* in the game menu). Both run the same game file with the
same emulator; one hosts (player 1), the other joins with the host's address (player 2). VeyAmux checks that it is the
same game, picks the delay from the round trip and keeps both games identical. Over the internet the host forwards
TCP port 55435. Light guns, the mouse and touch are not sent, so gun games cannot be played this way. Only play with
people you trust.

### Games
- **Save slots:** six save states per game in the game menu, each with a picture of the moment it was saved. F2 / F4
  stay the quick slot.
- **Retro TV has five looks:** CRT-Geom, CRT-Lottes, CRT-Easymode, zfast-CRT (light, for handhelds) and LCD (a
  handheld's pixel grid), the most used shader presets of the retro community, ported from libretro's slang-shaders.
- **Icons** for every system on the Games page.

### Recording, replay and stream
- **Microphone** (*Record*): your voice as a commentary, never through your speakers, with **noise suppression**
  (RNNoise) that takes away fans, keyboards and hum. It listens only while something records, keeps a replay or
  streams.
- **Webcam** (*Record*): your camera in a corner of recordings, the replay and the stream (four corners, three
  sizes), not on your own screen. The camera only runs while one of those is on.
- **Frame generation in recordings:** with VeyAmux's own frame generation the recording gets the in-between frames
  too, so it is as smooth as the screen.
- **NVENC** on NVIDIA graphics cards (after VA-API, before the CPU).
- **Safe recordings:** a recording reaches the disk about every second (before, nothing was written for the first
  10 seconds), becomes an ordinary MP4 that every player and editor can seek in when it ends, and is repaired the
  next time VeyAmux starts if it was cut off.
- **GPU-direct recording** (experimental, off by default): the hardware encoder (VA-API) reads the picture straight
  from graphics memory, with no copies through the processor. If the driver does not allow it, VeyAmux copies as
  before.

### Sound
- **Measure A/V sync** (*Sound*, capture cards): play an A/V sync test video (a white flash with a beep each second)
  on the console or PC, and VeyAmux measures when the flash is shown and the beep is heard, and offers the audio delay
  that evens it out.

### Controller and menus
- **Steering with a controller** is more predictable: the first press only shows where you are, each page remembers
  its place, and the directions go to what is really there in that direction.
- **Steam's keyboard** opens on **X** (not Y) and always at the bottom of the screen.
- **Start screen parts:** *System → On the start screen* turns off what you do not use (Capture card, Remote Play,
  Games, Media). Nothing is deleted.
- **Easier to read:** brighter secondary text and larger small text across the menus.
- **VeyAmux Debug:** benchmark steps for VeyAmux + MihawkGen 3×, 4× and with the HUD lock.

### Fixes
- The demo's controls are no longer hidden under the Retro theme's bottom bar.

Everything new in 2.5 (VeyAmux's own frame generation, 2× to 4×) is in the
[2.5 release notes](https://github.com/8BiTw0LF/VeyAmux/releases/tag/VeyAmux-V.2.5).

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
