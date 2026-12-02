## VeyAmux-V.2.4

**PlayStation Remote Play over the internet**, streaming services on the Media page, a lot more of the controller
on the PlayStation, and a start screen that moves and plays music.

### New
- **PlayStation over the internet:** play your PS5 or PS4 away from home, from a hotspot or another network. Sign in
  to PlayStation Network once more in the Remote Play window; a console that is not on your network is then reached
  through PSN by itself.
- **PlayStation stream:**
  - **Picture:** 360p and 540p next to 720p and 1080p, and the bitrate automatic or 5 to 30 Mbit/s.
  - **Controller:** DualSense haptics on, as rumble or off, and the vibration strength. **Motion** (gyro) from a
    DualSense, DualShock 4 or a Steam Deck. The **touchpad** from the touchscreen or mouse on the picture, or from a
    handheld's own touchpads (Steam Deck, Legion Go and others). The PS5's **microphone** from the menu.
  - **Select is the PS button:** a tap is a PS press, held it is the PS button held. Select + Start is still VeyAmux's
    menu and sends nothing to the console (Select no longer opens the console's share screen).
  - **When the stream ends:** ask, put the console in rest mode, or leave it on.
  - On handhelds the Remote Play window fills the screen.
- **Your PC (Moonlight): Wake-on-LAN.** A PC that is off or asleep gets a *Wake* button, and *Play* wakes it and waits
  for it.
- **GeForce NOW: HDR** (H.265, 10-bit) as an option.
- **Xbox Cloud: the microphone** as an option.
- **Streaming services on the Media page:** Netflix, Prime Video, Disney+ and HBO Max, under *Streaming*. The service
  plays in VeyAmux's own browser (the one Xbox Cloud uses), and its picture gets VeyAmux's upscaling and processing.
  Protected films need Widevine, which VeyAmux never ships: it uses the copy from your own Chrome, Chromium, Brave or
  Firefox. A streaming service's picture and sound are never recorded, kept for a replay, streamed or screenshotted.
- **Nintendo DS:** the touchscreen works with the mouse or the touchscreen on the game's picture.
- **A moving start screen,** one per theme: Vice is a neon seafront at sunset with palms swaying in the wind, Code
  falling code, Inferno flames, and Retro is beige console plastic with a power LED that blinks now and then. It runs
  only on the start screen and stops as soon as anything plays (*System → Moving background* turns it off).
- **Start music:** "Nexus 3" by 8BiTw0LF fades in on the start screen at a low volume and pauses whenever anything
  plays. Turn it off with the note button on the start screen or under *System*; VeyAmux remembers your choice.

### Fixes
- The first install of VeyAmux's browser always failed ("Cannot create a temporary folder"); it works the first time
  now.
- The PlayStation sign-in fetches VeyAmux's browser first, so it no longer ends on a blank page in Steam's Game Mode,
  and a console that cannot be reached says why.
- VeyAmux no longer crashes when it is closed during an Xbox Cloud stream.

Everything new in 2.3 (your PC through Sunshine, GeForce NOW, Xbox Cloud Gaming and more) is in the
[2.3 release notes](https://github.com/8BiTw0LF/VeyAmux/releases/tag/VeyAmux-V.2.3).

### Download
Already on 1.6 or newer? VeyAmux offers the update by itself (on the start screen and under *System*). Otherwise,
download `VeyAmux-x86_64.AppImage` below, make it executable (`chmod +x`) and run it.

VeyAmux includes no emulators, BIOS files or games: the emulators are your RetroArch's or libretro's own builds, under
their own licences. Lossless Scaling frame generation still needs your own copy of Lossless Scaling (Steam) and
lsfg-vk. FSR 4 is AMD's (MIT); the add-on is an unofficial build and not from AMD. The GeForce NOW add-on is built
from OpenNOW's sources, and ungoogled-chromium is its own project's official build: neither is part of the AppImage.
Widevine is never included. GeForce NOW is NVIDIA's, Xbox Cloud Gaming is Microsoft's, Remote Play is Sony's, and
Netflix, Prime Video, Disney+ and HBO Max belong to their companies; VeyAmux is not made or endorsed by any of them.
