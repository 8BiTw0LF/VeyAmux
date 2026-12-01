## VeyAmux-V.2.3

**Remote Play is now four services in one window:** PlayStation, your own PC, GeForce NOW and Xbox Cloud Gaming.
Press **Remote Play** on the start screen. Every service gets all of VeyAmux's picture processing, frame generation,
recording and streaming.

### New
- **Your PC (Moonlight):** play the games and the desktop of a PC running Sunshine (free). Add the PC by its address,
  pair it once with a PIN, and pick an app. 720p to 4K, 30 to 120 fps, HDR, sound, controller and rumble; a DualSense
  stays a DualSense on the PC (adaptive triggers).
- **GeForce NOW:** your whole GeForce NOW library with your own NVIDIA account, through OpenNOW (free and open source,
  not made by NVIDIA). A small add-on (about 20 MB) is downloaded when you ask for it. Sign in with a code on NVIDIA's
  page. VeyAmux follows the queue, can continue or end a session already running on the account, and on the free tier
  plays the queue's ad itself.
- **Xbox Cloud Gaming:** with Better xCloud, in a browser that runs out of sight (ungoogled-chromium, about 150 MB,
  downloaded when you ask for it). One button, *Start Xbox Cloud*: if you are not signed in, a sign-in window opens and
  closes by itself when you are in. The controller plays and steers Xbox's own menus; the Xbox / PS button opens the
  stream menu. Game Pass gives the whole cloud library; without it, games you own and free-to-play games (Microsoft
  decides which).
- **PlayStation:**
  - DualSense **haptics and adaptive triggers** on a PS5 (USB; over Bluetooth the haptics become rumble).
  - The PSN sign-in opens in VeyAmux's own browser (when Xbox Cloud's browser is installed) and is handed back by
    itself: no address to copy.
  - **Rest mode from the menu:** *Put the console in rest mode* (Select + Start) sends the console to sleep and closes
    the stream.
- **Continue playing** on the start screen also holds Remote Play streams from every service, with the game's box art
  (Xbox Cloud, your PC, GeForce NOW) and a small service icon. Closing a stream from the menu ends it on the service
  too, so nothing is left running.
- **Typing with a controller:** under Steam (Game Mode, Big Picture, Steam Deck and other handhelds) **X** opens
  Steam's own on-screen keyboard on the nearest text field, and what you type shows at the top of the screen, above
  the keyboard.
- The Steam library artwork shows the new services.

### Fixes
- PlayStation: the login passcode no longer freezes VeyAmux; a woken console that sends no picture is connected again
  by itself; "already in use" right after a start is tried again; a stream that fails closes and says why.
- The Steam shortcut starts on the start screen again, not in Remote Play or on an unplugged capture card.
- The demo buttons fit in the Retro theme.
- Full reports hide the login passcode too.

Everything new in 2.2 (Nintendo 64, Dreamcast, PSP, RetroAchievements, run-ahead, rewind and more) is in the
[2.2 release notes](https://github.com/8BiTw0LF/VeyAmux/releases/tag/VeyAmux-V.2.2).

### Download
Already on 1.6 or newer? VeyAmux offers the update by itself (on the start screen and under *System*). Otherwise,
download `VeyAmux-x86_64.AppImage` below, make it executable (`chmod +x`) and run it.

VeyAmux includes no emulators, BIOS files or games: the emulators are your RetroArch's or libretro's own builds, under
their own licences. Lossless Scaling frame generation still needs your own copy of Lossless Scaling (Steam) and
lsfg-vk. FSR 4 is AMD's (MIT); the add-on is an unofficial build and not from AMD. The GeForce NOW add-on is built
from OpenNOW's sources, and ungoogled-chromium is its own project's official build: neither is part of the AppImage.
GeForce NOW is NVIDIA's, Xbox Cloud Gaming is Microsoft's and Remote Play is Sony's; VeyAmux is not made or endorsed
by them.
