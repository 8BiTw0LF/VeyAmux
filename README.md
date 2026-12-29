<p align="center">
  <img src="packaging/veyamux.svg" width="96" alt="VeyAmux logo">
</p>

<h1 align="center">VeyAmux</h1>

<p align="center">
  A <b>Linux</b> capture-card viewer and video player that enhances the picture on your graphics card,
  <br>shipped as a single <b>AppImage</b>.
</p>

<p align="center">
  Upscaling (NIS · SGSR · FSR&nbsp;3.1.6 · <b>FSR&nbsp;4</b> AI upscaling) · AMD Anti-Lag / NVIDIA Reflex · noise reduction · anti-flicker · FSR&nbsp;3.1.6 TAA · <b>VeyAmux frame generation</b> 2× to 4× (free) or Lossless Scaling ·
  HDR · <b>Remote Play</b>: PlayStation (PS5 / PS4, at home or over the internet), your PC (Sunshine), GeForce NOW and Xbox Cloud · <b>Media</b>: your folders, Jellyfin, Plex and streaming services, with subtitles ·
  <b>Games</b>: 30 retro consoles up to N64, Dreamcast and PSP, from your own folder, with box art, RetroAchievements, light guns and netplay · Retro TV (five CRT / LCD looks) and pixel-perfect scaling · replay, recording (microphone, webcam) and
  live streaming · window or screen as a source · built-in 3D demo · controller support · Steam Deck · one-click Steam
  shortcut with artwork · moving start screen with music · 8 languages
  <br>
  <a href="https://github.com/8BiTw0LF/VeyAmux/releases/latest"><b>Download the latest release</b></a> ·
  GPL-3.0 (the program: AGPL-3.0, see below) · Linux port of <a href="https://github.com/Likely7/Veyra-NRVideo">Veyra-NRVideo 2.1.5</a>
</p>

<p align="center">
  <img src="docs/images/start.png" width="720" alt="VeyAmux's start screen: What do you want to play? with four cards (Capture card, Remote Play, Games, Media), the demo buttons (720p and 1080p, 30 and 60 fps), the four themes and the language choice">
</p>

---

## New in 2.7

**2.7.2:** the sound of a capture card stays with the picture in long sessions, no blended picture when a game cuts to
another scene, and new start music for Code.

**2.7.1:** new moving backgrounds in all four themes (Vice is a rainy neon street under a full moon), and the start music
plays in each theme's own style: change the theme, and the tune goes on from where it is.

**Smoother and cleaner frame generation, LSFG 4.0 and 4× with Lossless Scaling, a start screen of its own for every theme,
and a safer netplay.**

<p align="center">
  <img src="docs/images/themes.jpg" width="900" alt="VeyAmux's start screen in its four themes: Vice with neon signs on a rainy street under a full moon, Code as a green terminal between walls of falling katakana, Inferno with tall banners over a river of lava, and Retro with four game cartridges on the top of a beige console">
</p>

- **VeyAmux's own frame generation (free, 2× to 4×):**
  - **Much smoother:** when its frames fill the screen (a 30 fps game at 4× on 120 Hz, a 60 fps game at 2×), every frame
    gets exactly one screen refresh. Before, they could come in clumps, and some were lost. On other screens a precise
    clock spaces them. It uses VSync for this.
  - **Clean picture edges when the camera turns:** what is just coming into the picture now moves with its surroundings.
    Before, the ground in the corners could look torn. Measured on a turning test scene at 4× against the true frames,
    the lower edge went from 36.1 to 42.2 dB (PSNR, higher is better).
- **Themes:** the start screen has its own layout in each theme: neon signs (Vice), a terminal (Code), banners over the
  fire (Inferno) and game cartridges (Retro). The text now reads on every background, and everything fits in a small
  window.
- **Lossless Scaling:**
  - **LSFG 4.0**, with lsfg-vk 2.1 (VeyAmux installs it, or updates the lsfg-vk 2.0 in your home folder with one button).
    Choose the model yourself: *Auto*, *LSFG 4.0* or *LSFG 3.1*.
  - **Much less ghosting and judder:** VeyAmux could show the same picture to lsfg-vk again and again (measured here: about
    65 times a second for a film with one picture a second), so many of its frames were made from copies. The window
    is now drawn once per new picture. This helps 2× and 3× too.
  - **Fixed 4×** (a 30 fps game at 120 fps), and **Auto**, which picks 2×, 3× or 4× from the game and your screen.
  - **Motion detail:** 50, 75 or 100 %, or by your screen's size and the game's rate. Higher follows small and fast things
    more exactly.
  - **HDR:** lsfg-vk 2.1 is told when VeyAmux sends HDR10 or scRGB to the screen.
  - The menu shows what lsfg-vk is running with.
- **PS5 Remote Play with a DualSense:** its touchpad works with two fingers and the click, and no longer moves the
  desktop's pointer. Haptics also work on sound setups that name the controller's output differently
  (thanks to [@bnp800](https://github.com/bnp800), [#7](https://github.com/8BiTw0LF/VeyAmux/pull/7)).
- **Netplay is safer:** while you waited as host, someone else who could reach your computer could skip the check, get
  your save state and take player 2's place. The host now only listens to a VeyAmux with the same emulator and game.
  **Update before you host a game.**
- **Fixes:** a video file is opened again after the restart that turns Lossless Scaling on or off; 65 messages (most of
  them in GeForce NOW) are now in all 8 languages; Moonlight always checks that it is talking to the PC you paired.

## New in 2.6

**2.6.1:** *Protected areas* for frame generation (draw up to four on the picture: a minimap, health bars or subtitles
keep the real frame), the screen stays on while something plays, and a native Wayland window works (Qt's Wayland
plugins were missing from the AppImage).

**Light guns, netplay and a lot more for recording.**

- **Light guns:** arcade gun games (FinalBurn Neo, 175 romsets: Operation Wolf, Point Blank, Time Crisis, The House of
  the Dead, ...) and console guns (NES Zapper, Super Scope, Justifier, Menacer, Light Phaser, GunCon, Virtua Gun) in
  about 90 known console gun games. Any PC light gun that works as a mouse (Retro Shooter, Sinden, GUN4IR, AimTrak),
  two guns at once, and the Sinden's white border (off by default) and joystick mode. **Light gun games** on the Games
  page finds them by itself.
- **Netplay:** play a retro game with a friend over the network. One hosts, the other joins with the host's address;
  VeyAmux checks that it is the same game and keeps both games identical.
- **Save slots:** six save states per game, each with a picture of the moment it was saved.
- **Retro TV has five looks:** CRT-Geom, CRT-Lottes, CRT-Easymode, zfast-CRT and LCD, the most used shader presets of
  the retro community.
- **Recording:**
  - **Microphone** with noise suppression (RNNoise), as a commentary in recordings, the replay and the stream.
  - **Webcam** in a corner of recordings, the replay and the stream.
  - **Frame generation in recordings:** the in-between frames are recorded too.
  - **NVENC** on NVIDIA graphics cards.
  - **Safe recordings:** on disk about every second, an ordinary MP4 when they end, and repaired if cut off.
  - **GPU-direct recording** (experimental): the encoder reads the picture straight from graphics memory.
- **Measure A/V sync** for capture cards, with a flash-and-beep test video, and the audio delay that evens it out.
- **Controller:** steering the start screen and the menu is more predictable (the first press only shows where you
  are, each page remembers its place, and up / down / left / right go to what is really there). Under Steam, **X** opens
  Steam's keyboard, always at the bottom of the screen.
- **Start screen:** *System → On the start screen* turns off what you do not use (Capture card, Remote Play, Games,
  Media). The Games page has an icon for each system.
- **Easier to read:** brighter secondary text and larger small text across the menus.
- **Fixes:** the demo's controls are no longer hidden under the Retro theme's bottom bar.

## New in 2.5

**2.5.1:** frame generation is cleaner: *VeyAmux + MihawkGen* is now the default (the least noise on fine detail), and
*Lock the HUD* no longer leaves specks on fast-moving fine patterns.

**VeyAmux's own frame generation replaces AMD FSR 3.1.6 frame generation.** It is free, runs on any Vulkan graphics
card, needs nothing from the game (it works from the captured pictures alone) and is now the default. It makes
**2×, 3× or 4×** the frames (30 → 60 / 90 / 120 fps, 60 → 120 / 180 / 240 fps), as many as your screen can show.

<p align="center">
  <img src="docs/images/menu-tabs.jpg" width="900" alt="Three tabs of VeyAmux 2.5's menu: Frame generation (Off, Lossless Scaling Fixed 2× and 3×, VeyAmux 2× to 4× with the frames per real frame, Lock the HUD and Even out frame pacing), Record and System">
</p>

### Why FSR 3.1.6 frame generation was removed

Measured with VeyAmux's built-in benchmark on a Radeon RX 9070 XT (RADV, Mesa 26.3.1) with a 4K capture card, and
with a hold-out test on 60 fps recordings of three games (every second frame is left out, each method makes it, and
the result is compared with the real frame).

**GPU time and latency, 4K, game at 30 fps (VeyAmux Debug 2.4.203):**

| | GPU per generated frame | Capture → screen | Frame-to-frame jitter | Frames per real frame |
|---|---|---|---|---|
| AMD FSR 3.1.6 | 7.07 ms | 26.8 ms | 3.39 ms | 2 |
| **VeyAmux 2×** | **2.86 ms** (2.5× less) | **22.5 ms** (4.3 ms sooner) | **2.38 ms** | 2 |
| VeyAmux 3× | 3.71 ms | 23.3 ms | 2.72 ms | 3 |
| VeyAmux 4× | 4.57 ms | 24.2 ms | 2.74 ms | 4 |

With a 4K **60 fps** game (2.4.199), FSR 3.1.6 needed 9.2 ms per generated frame, more than the 8.3 ms a frame has at
120 fps (with the rest of the picture processing, **127 %** of it), so it could not keep up. VeyAmux needed 3.3 ms there,
and its 4× costs less than FSR's 2×.

**Picture quality (PSNR in dB, higher is better; two clips per game, 960×540):**

| | Racing (Gran Turismo) | Third-person shooter | Dark 2D game |
|---|---|---|---|
| AMD FSR 3.1.6 | 31.52 / 32.15 | 25.51 / 31.12 | 57.84 / **52.37** |
| **VeyAmux** | **32.06 / 32.47** | **26.77 / 31.57** | **58.11** / 52.05 |
| Blend of the two frames (reference) | 28.21 / 28.19 | 21.89 / 25.59 | 56.43 / 40.51 |

VeyAmux is ahead in five of the six clips. In the sixth, FSR's lead comes from the parts of the picture that stand still:
its in-between frames are softer than the real ones there, which happens to match the video's compression noise
better, while VeyAmux keeps the real frames' detail.

### How it works

- **Motion from the pictures:** a dense, sub-pixel motion field (VeyAmux's own coarse-to-fine estimator, at up to
  ~1000 pixels wide and refined per pixel) plus AMD FidelityFX optical flow (MIT) on a half-size copy at 4K.
- **A choice per pixel:** for every pixel of the in-between frame, the field's vector, its neighbours' and the block
  flow's compete on how well they explain both real frames; most pixels stop at the first. Both frames are then read
  along the winner with a sharp (Lanczos) filter and mixed, the nearer frame counting more; where they disagree strongly
  (something appears or disappears), the side whose motion fits is taken.
- **3× and 4×** share one motion estimate: each extra frame costs about 0.85 ms at 4K. VeyAmux lowers the multiplier
  by itself to what the screen shows (30 fps × 4 needs 120 Hz), and spaces the frames evenly.
- **Lock the HUD** and **Even out frame pacing** work as before. The fps line shows e.g. *→ 120 fps (VeyAmux 4×)*.

**Upgrading:** if you used *AMD FSR 3.1.6 2×*, VeyAmux 2× is chosen for you. Lossless Scaling (Fixed 2× / 3×) is
unchanged for those who own it. FSR 3.1.6 *upscaling* and *TAA* stay.

**Also new:** the performance report and benchmark show frame generation's GPU time per part (optical flow / motion /
in-between frame), and `veyamux-fg-test` measures frame-generation quality on any recording (`--mult 3|4` too).

## New in 2.4

**2.4.2:** a one-click installer for the Steam Deck and Steam Machine (`VeyAmux-Installer.desktop`, see [Installation](#installation)), and a new Vice start screen: a neon street whose palms sway and whose signs flicker on their own.
**2.4.1:** a **Quit VeyAmux** button (start screen, menu, and the bottom bar next to home), the mouse pointer hides by itself while something plays, the bottom bar follows the theme and is larger on handhelds, and *Add to the application menu* (*System*).

**PlayStation Remote Play over the internet**, streaming services on the Media page, a lot more of the controller on
the PlayStation, and a start screen that moves and plays music.

- **PlayStation over the internet:** play your PS5 or PS4 away from home, from a hotspot or another network. Sign in
  to PlayStation Network once more in the Remote Play window; a console that is not on your network is then reached
  through PSN by itself.
- **PlayStation stream:**
  - **Picture:** 360p and 540p next to 720p and 1080p, and the bitrate automatic or 5 to 30 Mbit/s.
  - **Controller:** DualSense haptics on, as rumble or off, and the vibration strength. **Motion** (gyro) from a
    DualSense, DualShock 4 or a Steam Deck. The **touchpad** from the touchscreen or mouse on the picture, or from a
    handheld's own touchpads (Steam Deck, Legion Go and others). The PS5's **microphone** from the menu.
  - **Select is the PS button:** a tap is a PS press, held it is the PS button held. Select + Start is still VeyAmux's
    menu and sends nothing to the console.
  - **When the stream ends:** ask, put the console in rest mode, or leave it on.
  - On handhelds the Remote Play window fills the screen.
- **Your PC (Moonlight): Wake-on-LAN.** A PC that is off or asleep gets a *Wake* button, and *Play* wakes it and waits
  for it.
- **GeForce NOW: HDR** (H.265, 10-bit) and **Xbox Cloud: the microphone**, both as options.
- **Streaming services on the Media page:** Netflix, Prime Video, Disney+ and HBO Max, under *Streaming*. The service
  plays in VeyAmux's own browser, and its picture gets VeyAmux's upscaling and processing. Protected films need
  Widevine, which VeyAmux never ships: it uses the copy from your own Chrome, Chromium, Brave or Firefox. A streaming
  service's picture and sound are never recorded, kept for a replay, streamed or screenshotted.
- **Nintendo DS:** the touchscreen works with the mouse or the touchscreen on the game's picture.
- **A moving start screen,** one per theme: Vice is a neon seafront at sunset with palms swaying in the wind, Code
  falling code, Inferno flames, and Retro is beige console plastic with a power LED that blinks now and then. It runs
  only on the start screen and stops as soon as anything plays (*System → Moving background on the start screen* turns it off).
- **Start music:** "Nexus 3" by 8BiTw0LF fades in on the start screen at a low volume and pauses whenever anything
  plays. The note button on the start screen and *System* turn it off, and VeyAmux remembers it.
- **Fixes:** the first install of VeyAmux's browser works (it always failed the first time), the PlayStation sign-in
  no longer ends on a blank page in Steam's Game Mode, and VeyAmux no longer crashes when closed during an Xbox Cloud
  stream.

## New in 2.3

**Remote Play is now four services in one window:** PlayStation, your own PC, GeForce NOW and Xbox Cloud Gaming.
Every one of them gets all of VeyAmux's picture processing, frame generation, recording and streaming.

- **Your PC (Moonlight):** play the games and the desktop of a PC running [Sunshine](https://github.com/LizardByte/Sunshine)
  (free). Add the PC by its address, pair it once with a PIN, and its apps are listed. 720p to 4K, 30 to 120 fps, HDR,
  sound, controller and rumble; a DualSense stays a DualSense on the PC (adaptive triggers).
- **GeForce NOW:** your whole GeForce NOW library with your own NVIDIA account, through
  [OpenNOW](https://github.com/OpenCloudGaming/OpenNOW) (free and open source, not made by NVIDIA). A small add-on
  (about 20 MB) is downloaded when you ask for it. Sign in with a code on NVIDIA's page; VeyAmux follows the queue, can
  take up or end a session that is already running, and on the free tier plays the queue's ad itself.
- **Xbox Cloud Gaming:** with [Better xCloud](https://github.com/redphx/better-xcloud), in a browser that runs out of
  sight ([ungoogled-chromium](https://github.com/ungoogled-software/ungoogled-chromium), about 150 MB, downloaded when
  you ask for it). One button, *Start Xbox Cloud*: if you are not signed in, a sign-in window opens and closes by itself
  when you are in. The controller plays and steers Xbox's own menus; the Xbox / PS button opens the stream menu.
  Game Pass gives the whole cloud library; without it, games you own and free-to-play games (Microsoft decides which).
- **PlayStation:**
  - **DualSense haptics and adaptive triggers** on a PS5 (USB; over Bluetooth the haptics become rumble).
  - **The PSN sign-in in VeyAmux's own browser**, handed back by itself (no address to copy).
  - **Rest mode from the menu:** *Put the console in rest mode* (Select + Start) sends the console to sleep and closes
    the stream.
  - A woken console that sends no picture is connected again by itself; "already in use" is tried again; the login
    passcode no longer freezes VeyAmux.
- **Continue playing** on the start screen now also holds Remote Play streams from every service, with the game's box
  art (Xbox Cloud, your PC, GeForce NOW) and a small service icon. Closing a stream from the menu also ends it on the
  service, so nothing is left running.
- **Typing with a controller:** under Steam (Game Mode, Big Picture, Steam Deck and other handhelds) **X** opens
  Steam's own on-screen keyboard on the nearest text field, and what you type shows at the top of the screen, above
  the keyboard.
- **Fixes:** the Steam shortcut starts on the start screen again (not in Remote Play or on an unplugged capture card),
  and the demo buttons fit in the Retro theme.

## New in 2.2

**2.2.2:** L2 and R2 are analog again in PlayStation Remote Play (throttle and brake). **2.2.1:** controls reach the game at once when the menu closes, and the emulator uses less CPU.

- **More consoles:** **Nintendo 64**, **Dreamcast**, **PSP** and **Nintendo DS**. The emulators that draw with OpenGL
  (N64, Dreamcast, PSP) get an OpenGL context from VeyAmux (GLX on the desktop's graphics card, EGL without X), and their
  picture goes through all of VeyAmux's processing like any other game. PPSSPP's own files are fetched by themselves.
- **RetroAchievements:** sign in once on the Games page (*RetroAchievements*), and achievements are checked in every
  game RetroAchievements knows; an unlock shows at the top of the screen. Softcore: save states, rewind and run-ahead
  stay on. Only a token is kept, never your password.
- **Run-ahead, rewind and Continue:**
  - **Run-ahead** (1 or 2 frames) removes the emulated console's own input delay.
  - **Rewind** goes up to about 20 seconds back: hold **L2** on consoles without L2 (NES, SNES, Mega Drive, Game
    Boy, ...) or **Backspace**.
  - **Continue:** a game you quit is kept where you were. The Games page and the start screen offer *Continue* and
    *Start over*.
- **Up to 4 players:** each controller becomes its own player the first time it presses a button. Steam Input's copy
  of a controller is recognised and never becomes an extra player.
- **Settings per console:** run-ahead, rewind, the **emulator** (when there are several) and a **controller layout**
  (*Controls* in the menu, each console button and the controller button it sits on, changed with the controller).
  A profile saved while a game runs is used for every game of that console, so Retro TV can be on for the SNES
  only.
- **Crash-safe emulators:** a game runs in a process of its own, so an emulator that crashes ends the game with a
  message, and VeyAmux carries on.
- **Search** on the Games page (as you type, across every console) and on Jellyfin and Plex.
- **Media:**
  - *Skip intro* and *Skip credits* (Jellyfin's media segments, Plex's markers); A on the controller takes it.
  - The **next episode** starts by itself after 10 seconds.
  - **Quality:** the file as it is, or converted by the server to 20, 8 or 4 Mbit/s for a slow network or away from
    home.
  - Pictures on the seek bar while you drag.
  - **Subtitle size** in four steps, and **5.1 sound** to a surround system or soundbar (*Sound*).
- **Start screen:** *Continue playing* with your last games, and *System → Start in* opens VeyAmux straight on the
  Games or Media page (handy from Steam's Game Mode).
- **Large libraries** open at once: posters are only fetched for what is on screen, and the Media and Games pages only
  make the cards you can see. 1500 films or 700 arcade games no longer freeze the mouse or the controller.
- **Smaller things:** *Anti-flicker* is the first setting under *Picture*. The menu has *Back to the start screen* for
  any source (also the demo, with the controller). The Steam artwork is new and lists what VeyAmux does. More BIOS
  files are kept out of the game lists. VeyAmux Debug has its own taskbar entry.

## New in 2.1

**2.1.1:** a setting for what a click or tap on the picture does and to turn the touchscreen off (*System → Click and
touch*), a clear pause sign, and games no longer show a film's sound and subtitle tracks.

- **Media** (in place of *Video file*): your films and series from **your own folders**, a **Jellyfin** server and a
  **Plex** server, as posters with *Continue watching*.
  - **Jellyfin:** sign in with your user name and password, or with *Quick Connect* (a code you confirm in another
    Jellyfin app).
  - **Plex:** sign in on plex.tv in your browser; every server of the account is added. At home Plex is free; outside
    your home network Plex wants Plex Pass or a Remote Watch Pass.
  - **Libraries:** a film or series library opens on *All*, *Recently added*, *Not watched* and *Categories*
    (genres). Series open on their seasons and episodes.
  - **Played where you left off:** the position goes back to the server (or, for your own files, is remembered), so
    *Continue watching* is the same in VeyAmux, the Jellyfin app and the Plex app.
  - Films are played as they are stored (no transcoding on the server) with all of VeyAmux's processing: FSR 4
    upscaling, noise reduction, HDR and frame generation work on films too.
- **Subtitles** for every video: the tracks inside the file (SubRip, ASS, WebVTT, and the pictures of Blu-ray (PGS) and
  DVD subtitles), files beside the video (`Film.da.srt`, also in Windows-1252) and the subtitle files Jellyfin and Plex
  keep. The language you pick is remembered for the next films.
- **Sound tracks:** choose language and format (e.g. *English · AC3 5.1*, *Danish · Commentary*); the language is
  remembered too. Both have a button in the bottom bar and a row at the top of the menu.
- **Games:** retro games from your own folder, played inside VeyAmux, with every picture feature (upscaling, Retro TV,
  frame generation, recording).
  - **Sorted by itself:** pick one folder; every game is sorted under its system by the folder it lies in (the names
    RetroArch, ES-DE, EmuDeck, RetroDECK and Batocera use all work), else by its file type, else (CD images) by the
    disc's own header. `.zip`, `.7z` and `.rar` are unpacked when the emulator cannot read them.
  - **No emulator to choose:** VeyAmux uses one you already have (RetroArch's, also the Flatpak) or fetches libretro's
    own build the first time a system is played. 26 systems from the 70s to the 90s: NES, Super Nintendo, Game Boy
    (Color, Advance), Virtual Boy, Mega Drive, Master System, Game Gear, SG-1000, Mega-CD, 32X, Saturn, PC Engine (and
    CD), PlayStation, Atari 2600, 7800 and Lynx, Neo Geo Pocket, WonderSwan and arcade (FinalBurn Neo).
  - **Box art** from libretro's thumbnails with one button (*Get box art*), near names found too; arcade games get
    their full titles and box art from FinalBurn Neo's game list. Your own picture works as well.
  - **Games on several discs** (*Disc 1*, *Disc 2*) are one game; the menu changes the disc when the game asks.
  - **BIOS files** among your games are kept out of the list and copied to the BIOS folder, where the emulators look
    for them.
  - Save states, battery saves, the controller (rumble too) and the keyboard; the game pauses while the menu is open.
- **A home button** in the bottom bar brings you back to the start screen, or to the page the film or game came from.

<p align="center">
  <img src="docs/images/media.jpg" width="800" alt="The Media page: a Plex server's film library as posters, with how far a film was watched under its poster">
  <br><sub>A Plex film library on the Media page.</sub>
</p>

<p align="center">
  <img src="docs/images/games.jpg" width="800" alt="The Games page: the systems on the left with how many games each has, and Mega Drive games with their box art">
  <br><sub>The Games page: systems on the left, box art fetched by VeyAmux.</sub>
</p>

## New in 2.0

**2.0.1:** less delay on a console's dashboard and menus (*Even out frame pacing* no longer holds pictures that hardly
move).

- **AMD FSR 4, AI upscaling, on Linux.** AMD's machine-learning upscaler (FSR 4.0.2, which AMD published under the
  MIT licence) runs through standard Vulkan. Pick *FSR 4* under *Picture*; VeyAmux downloads it once as a free, checked
  add-on (about 10 MB, built in the separate [VeyAmux-FSR4](https://github.com/8BiTw0LF/VeyAmux-FSR4) project). It
  upscales 1.5×, 2× and 3×, and at *Native* it works as AI anti-aliasing.
  - **RDNA 4 (RX 9000):** AMD's own **FP8 model on the matrix units** (VK_KHR_cooperative_matrix, VK_EXT_shader_float8,
    Mesa 26.3 or newer). On an RX 9070 XT it costs about as much as FSR 3.1: **3.8 ms** for a 4K picture, 3.4 ms for
    1080p → 4K.
  - **Other GPUs** with Vulkan 1.3 and 8-bit dot products (AMD RDNA 2 and 3, NVIDIA Turing or newer, Intel Arc): AMD's
    **INT8 model**, 1.4–1.6× heavier.
- **AMD Anti-Lag and NVIDIA Reflex** under *Display*. Measured honestly: they only shorten the queue to the screen,
  and that queue is only there when the graphics card is nearly full. On an RX 9070 XT with room to spare a picture
  reached the screen about 2 ms after VeyAmux finished it, with or without Anti-Lag, so it is off by default.
- **Upscalers in a clear order:** NIS, SGSR, FSR 3.1, FSR 4. FSR 1 is gone (it looked like SGSR and cost more); a
  saved FSR 1 becomes SGSR.
- **VSync with Lossless Scaling:** lsfg-vk's extra frames only come out evenly when every present waits for the screen,
  so VSync is now on while Lossless Scaling runs (about 2 ms from finished picture to screen, measured).
- **Fixes:** switching the capture card's mode no longer leaves it "in use by another program" (a held capture buffer
  kept the old device open); FSR 4 also works with FSR 3.1 frame generation; the Anti-Lag switch no longer stays grey.
- **[VeyAmux Debug](#veyamux-debug-test-build):** GPU hardware counters, a **capture-to-screen** measurement (when the
  picture is really on the screen) and FSR 4 FP8/INT8 steps in the benchmark.

## New in 1.9

**1.9.1:** VeyAmux no longer starts in the demo every time after you have tried it once (the Steam shortcut starts on
the last source, and the demo was remembered as one).

- **Find the best signal:** a test in the capture window (C) plays each sensible mode of your card for a few seconds
  and measures what reaches *your* PC: frame rate, how evenly the pictures are shown, broken pictures, delay, CPU and
  GPU. It names the best mode for **30, 60 and 120 fps games**, the one with the least delay, the sharpest, and one it
  recommends for the game you ran, each with **Use** and ☆. The answer depends on the USB controller, graphics card
  and CPU, so it is the same test on AMD, Intel and NVIDIA.
- **MJPEG decoded on the graphics card:** VA-API on AMD and Intel, NVDEC on NVIDIA, the CPU when neither can. The
  picture goes to the GPU as NV12 (a third of the data). F3 shows where it is decoded and how long it takes.
- **Frame generation up to 240 fps:** the pause for fast games now follows the screen. On a 240 Hz screen a 120 fps
  signal is doubled to 240 fps; on a 120 Hz screen it pauses as before, since the extra frames could not be shown.
- **Switching signals works again:** in 1.8 the picture could freeze when you changed mode or the card reconnected.
- **Faster FSR 3.1:** it reuses the motion estimate that noise reduction and anti-flicker already make (about 3 ms
  less GPU time per 4K picture with all three on).
- **[VeyAmux Debug](#veyamux-debug-test-build):** a test build next to VeyAmux, with full bug reports and a benchmark
  of what every setting costs on your machine.

<p align="center">
  <img src="docs/images/signal-test.png" width="560" alt="Find the best signal: six modes of a 4K capture card measured, with Recommended and Best for 30 fps games on 4K30 NV12, Least delay on 1080p60, Best for 60 and 120 fps games on 1440p120, and MJPEG decoded on the graphics card and the CPU">
  <br><sub>Find the best signal on an RX 9070 XT with a Live Gamer Ultra 2.1 and a 30 fps game.</sub>
</p>

## New in 1.8

- **Smoother frame pacing, less delay:** *Even out frame pacing* holds each picture only as long as it has to.
  Pictures from MJPEG at 60 fps now come evenly. A signal that is already even gets almost no extra delay, and F3
  shows the hold in ms. A new picture is also drawn at once, without waiting for the compositor.
- **Capture list:** the best modes come first (on a 4K card: 4K NV12 30, 1080p NV12 30, 4K MJPEG 60). Mark up to
  **three favourite signals** with ☆; the one used last is chosen automatically.
- **Steam's gamescope session (SteamOS, Big Picture):** frame generation no longer stops a few seconds after the mouse
  stops moving.
- **Fixes from a code review:** capture buffers, recording while the window is resized, resize stalls, the OBS
  source, private settings, checked updates and build tools. See [what was fixed and why](docs/REVIEW-FIXES.md).

New in 1.7: Remote Play by IP address. New in 1.6: the start screen and tabbed menu, updates from inside VeyAmux,
full-picture repeat detection, SMAA, texture/clarity/dehaze, comparison clips and *Check my setup* (several from
[PushFPS](https://github.com/DosukaSOL/PushFPS) 4.1, GPL-3.0). New in 1.5: frame pacing repair, sharp fit-to-window
scaling, HUD lock and the VRR warning. New in 1.4: SGSR upscaling and Abyssal Garden in 720p.
[All release notes](https://github.com/8BiTw0LF/VeyAmux/releases)

<p align="center">
  <img src="docs/images/steam-artwork.jpg" width="640" alt="VeyAmux's Steam library artwork: the background with the logo over it, the portrait cover and the wide cover">
  <br><sub>The artwork VeyAmux adds to your Steam library: background with logo, cover and wide cover.</sub>
</p>

## What is VeyAmux?

VeyAmux shows the picture from a **capture card** (a PlayStation, Xbox, Switch or another PC), over
**Remote Play** with no capture card (a **PS5 or PS4** at home or over the internet, your own **PC** through Sunshine,
**GeForce NOW** and **Xbox Cloud Gaming**), from a **window or a whole
screen** on your desktop, from your **films and series** (folders, Jellyfin, Plex) or from **retro games** in your own
folder, and makes it look better on your graphics card. It can:

- **upscale and sharpen** the picture with NVIDIA Image Scaling (NIS), Snapdragon Game Super Resolution (SGSR), AMD FSR 3.1.6 or AMD FSR 4 (AI upscaling, a free add-on);
- **remove noise**, grain and compression blocks, **calm flickering** detail, and smooth edges with FXAA, SMAA or FSR 3.1.6 TAA;
- **double, triple or quadruple the frame rate** for free with VeyAmux's own frame generation, or with Lossless Scaling and LSFG 4.0 (switch between them in the menu);
- **handle HDR**: tone-map HDR games for an SDR screen, or send real HDR to an HDR screen;
- **look like an old TV** with *Retro TV* (curved CRT glass, scanlines and phosphor stripes), or show retro games with
  **pixel-perfect** sharp, square pixels;
- **record, keep an instant replay and stream** to Twitch or YouTube, all encoded on the graphics card.

No capture card yet? The **built-in demo** renders a live 3D underwater world, so you can try all of it right away. The
menu can also be steered with a **game controller**, and on the **Steam Deck** and other handhelds it fills the screen
and works with touch.

It runs on most distributions without installing anything, and it is built for **low latency**. A captured frame is
uploaded to the GPU once, and everything else happens there. VeyAmux needs well under 1 ms of CPU time per 4K frame.

Developed and tested on **Bazzite** (KDE Plasma) with an **AMD RX 9070 XT** and an **AVerMedia Live Gamer Ultra 2.1**.

<p align="center">
  <img src="docs/images/demo-menu.jpg" width="800" alt="The built-in demo, Abyssal Garden, with VeyAmux's menu open on the Picture tab: upscaling, method, noise reduction, anti-aliasing and anti-flicker">
  <br><sub>The built-in demo with the menu (P) open on the Picture tab.</sub>
</p>

<p align="center">
  <img src="docs/images/menu-tabs.jpg" width="900" alt="Three tabs of VeyAmux's menu: Frame generation (Lossless Scaling and VeyAmux 2× to 4×, even out frame pacing), Record (instant replay, recording, live stream, comparison clips) and System (Check my setup, updates, performance report)">
  <br><sub>The Frame generation, Record and System tabs. The findings under <i>Check my setup</i> are from a test PC without a graphics card.</sub>
</p>

## What do I need?

Only the AppImage and a graphics card with Vulkan (any recent AMD, Intel or NVIDIA driver). **Lossless Scaling is only
needed for its own frame generation**, and everything else works without it:

| Feature | VeyAmux alone | + Lossless Scaling and lsfg-vk |
|---|:---:|:---:|
| Capture cards, video files, windows and screens | ✅ | ✅ |
| Media: your folders, Jellyfin, Plex (Plex outside the home network: Plex Pass / Remote Watch Pass), subtitles, sound tracks | ✅ | ✅ |
| Streaming services: Netflix, Prime Video, Disney+, HBO Max (your own subscription; Widevine from your own browser) | ✅ | ✅ |
| Games: 30 consoles up to N64, Dreamcast and PSP, and arcade (emulators fetched from libretro, BIOS files your own); RetroAchievements with your own account | ✅ | ✅ |
| Remote Play: PlayStation (PS5 / PS4, at home or over the internet), your PC (Sunshine) | ✅ | ✅ |
| Remote Play: GeForce NOW (your NVIDIA account) and Xbox Cloud Gaming (your Microsoft account; Game Pass for the whole library) | ✅ | ✅ |
| Upscaling: NIS, SGSR, FSR 3.1.6, FSR 4 | ✅ | ✅ |
| Noise reduction, anti-flicker, sharpness, anti-aliasing (FXAA, FSR 3.1.6 TAA), colour | ✅ | ✅ |
| HDR capture, HDR video files, HDR output, VRR mode | ✅ | ✅ |
| Retro TV (five CRT / LCD looks), pixel-perfect scaling | ✅ | ✅ |
| Built-in demo scene, controller in the menu | ✅ | ✅ |
| Instant replay, recording, screenshots, live streaming, OBS | ✅ | ✅ |
| Sound output choice, sound meter, audio delay, profiles | ✅ | ✅ |
| **Frame generation 2× / 3× / 4×**: VeyAmux (free, inside VeyAmux) | ✅ | ✅ |
| **Frame generation 2× / 3× / 4×**: Lossless Scaling | – | ✅ |

> Lossless Scaling is a paid application on Steam (by THS). lsfg-vk (CC BY-NC-ND 4.0) is a separate open-source project
> that runs its frame generation on Linux. Neither is included: VeyAmux finds and uses **your own** installation. If only
> an older lsfg-vk 1.x is installed, VeyAmux downloads lsfg-vk 2 from its official site and installs it for you.

## Features

### Sources
- **Built-in demo (no capture card needed)**: *720p* or *1080p* at *30* or *60 fps* on the start screen starts
  **Abyssal Garden**, an underwater world with kelp forests, light shafts, a shipwreck and manta rays. It is rendered live
  in 720p or 1080p on your graphics card and goes through VeyAmux exactly like a console's picture. So upscaling, noise
  reduction, Retro TV, frame generation, recording and streaming can all be tried on a moving 3D scene.
  - **Swim:** **W A S D**, **Q / E** down / up, **Shift** faster.
  - **Look around:** drag with the mouse.
  - **Viewpoints:** **1–6**.
  - **Controller:** sticks to swim and look, triggers for down / up, **Y** for the next viewpoint.
  - **Menu:** **P** or **Select + Start** opens it, and the game stops while it is open.

  The first start builds the world, which takes a few seconds.

  <p align="center">
    <img src="docs/images/demo.jpg" width="720" alt="Abyssal Garden in VeyAmux: a stone whale fluke between kelp, with the swimming controls shown at the bottom">
  </p>
- **Remote Play** (no capture card): press **Remote Play** on the start screen. The window has four tabs:
  PlayStation, PC (Moonlight), GeForce NOW and Xbox Cloud. Streams you played come back under *Continue playing* on
  the start screen, and closing one from the menu also ends it on the service.
- **PlayStation Remote Play** (PS5 and PS4, at home or over the internet): the *PlayStation* tab (or *PlayStation
  Remote Play* in the capture window).
  - **Once:** log in to PlayStation Network. When VeyAmux's browser is installed (it comes with Xbox Cloud), Sony's
    login page opens there and hands the answer back by itself. Otherwise it opens in your own browser, and you paste
    the address the browser ends on; VeyAmux reads your account ID from it.
  - **Once per console:** on the console open *Settings → System → Remote Play → Link Device* (PS5) or *Settings →
    Remote Play Connection Settings → Add Device* (PS4), and type the 8-digit number into VeyAmux.
  - **Console not found?** Type its IP address under *Add a console by IP address* (shown on the console under
    *Settings → Network → Connection Status*). VeyAmux then asks it directly, which also works across subnets, VPNs and
    firewalls that drop the answer to the network-wide search, and it can be registered even if it never answers the
    search.
  - **Then:** press **Play**. A console in rest mode is woken up. The picture (360p to 1080p, 30 or 60 fps, HDR on the
    PS5, the bitrate automatic or 5 to 30 Mbit/s) and the sound come straight into VeyAmux, with all its processing.
  - **Away from home:** a console that is not on your network is reached over the internet through PSN by itself
    (sign in to PSN once more after updating from 2.3 or older).
  - **Controller:** your controller plays the game while the menu is closed (any controller; a DualSense or DualShock 4
    touchpad click counts as the touchpad button). **Select + Start** still opens the VeyAmux menu. Rumble from the
    game reaches the controller. On a PS5 with a **DualSense** on USB, its haptics and adaptive triggers work too (over
    Bluetooth the haptics become rumble; haptics on, as rumble or off, and the strength, in the window). **Select**
    alone is the PS button (a tap, or held). **Motion** comes from a DualSense, DualShock 4 or Steam Deck. The
    **touchpad** can be the touchscreen or mouse on the picture, or a handheld's own touchpads. During PS5 play,
    VeyAmux reads up to two fingers and clicks from a DualSense touchpad and grabs it so it won't move the desktop
    pointer. The PS5's **microphone** is in the menu.
  - **Weak DualSense haptics?** With *Haptics* selected, check the DualSense output volume in your desktop sound
    settings as well as the vibration strength in VeyAmux. On a four-channel output the rear left and right channels
    drive the actuators. If you can adjust them separately, raise just those two, not the speaker or headphone volume.
  - **Rest mode:** *Put the console in rest mode* in the menu sends the console to sleep and closes the stream. (Remote
    Play cannot turn a console fully off.) *When the stream ends* in the window chooses: ask, rest mode, or leave it on.
  - **Delay:** the frame-time overlay (**F3**) shows the network, decoding and VeyAmux delay, their total, the bitrate
    and the packet loss. The console's own encoding (about 5–10 ms) cannot be measured.
  <p align="center">
    <img src="docs/images/remote-play.png" width="520" alt="The PlayStation Remote Play window: the linked PlayStation Network account, a registered PS5 with Play, login passcode and Forget, and the picture choices 720p/1080p, 30/60 fps and HDR">
    <br><sub>The Remote Play window (example console).</sub>
  </p>
  - Built on the protocol library of [chiaki-ng](https://github.com/streetpea/chiaki-ng), with its PSN hole punching
    for the internet.
- **Your PC (Moonlight)**: the games and the desktop of a PC running [Sunshine](https://github.com/LizardByte/Sunshine)
  (free). Add the PC by its IP address or name, press *Pair* and type the PIN into Sunshine's web page
  (`https://localhost:47990` on the PC), then pick an app. 720p to 4K, 30 to 120 fps, HDR (10-bit), sound, controller
  and rumble; with a DualSense, the PC gets a DualSense too (adaptive triggers). A PC that is off or asleep is woken
  over the network (Wake-on-LAN, *Wake* or *Play*). Built on
  [moonlight-common-c](https://github.com/moonlight-stream/moonlight-common-c).
- **GeForce NOW**: your GeForce NOW library with your own NVIDIA account, through
  [OpenNOW](https://github.com/OpenCloudGaming/OpenNOW) (free and open source; not made by NVIDIA). The add-on (about
  20 MB, built from OpenNOW's sources) is downloaded when you ask for it. Sign in with the code shown, on NVIDIA's page
  (the button opens it, or `static-login.nvidia.com` on your phone). VeyAmux follows the queue, offers to continue or
  end a session already running on the account, and on the free tier plays the queue's ad in VeyAmux. The sound comes
  from the stream; HDR (H.265, 10-bit) is an option in the window.
- **Xbox Cloud Gaming**: with [Better xCloud](https://github.com/redphx/better-xcloud) in
  [ungoogled-chromium](https://github.com/ungoogled-software/ungoogled-chromium), which runs out of sight (about
  150 MB, downloaded and checked when you ask for it). *Start Xbox Cloud* starts it; when you are not signed in, a
  window opens for the Microsoft sign-in and closes by itself afterwards. The controller plays and steers Xbox's own
  menus; in a game, the **Xbox / PS** button opens the stream menu (Better xCloud's settings are there too), and held
  it opens VeyAmux's menu. Game Pass gives the whole cloud library; without it, games you own and free-to-play games
  can be streamed (Microsoft decides which, and where). The microphone can be turned on in the window.
- **Capture cards** (V4L2 / UVC): every mode the card offers (NV12, YUYV, UYVY, P010 HDR, I420, RGB, MJPEG). The best
  come first: the largest uncompressed mode (recommended), 1080p uncompressed, and the same size at 60 fps. Mark up to
  three **favourite signals** with ☆; they come first, the one used last on top. If you pick a compressed MJPEG mode where the card also has an uncompressed one, VeyAmux says so. If the card drops out, or stalls when the console changes resolution, refresh rate or HDR,
  VeyAmux reconnects by itself.
- **Find the best signal** (in the capture dialog): VeyAmux plays each sensible mode of the card for a few seconds on
  *your* PC and measures what arrives: frame rate, how evenly, broken pictures, delay, CPU and GPU. It names the best
  mode for 30, 60 and 120 fps games (240 on a 240 Hz screen), the one with the least delay, the sharpest and one it
  recommends for the game that ran, with a **Use** button and ☆ on each. The
  answer depends on the whole machine (USB controller, graphics card, CPU), so it is the same test on AMD, Intel and NVIDIA.
- **MJPEG decoded on the graphics card**: VA-API on AMD and Intel, NVDEC on NVIDIA, the CPU when neither can. The
  picture goes to the GPU as NV12 (a third of the data of RGBA). F3 shows where it is decoded and how long it takes.
- **A window or a whole screen** (Wayland: KDE Plasma, GNOME, …): choose *Window or screen …* under **Capture**, and your
  desktop asks what to share, the same way OBS and Discord do. The picture gets all of VeyAmux's processing.
- **Video files** through FFmpeg, with hardware decoding (VA-API) on AMD and Intel.
- **Media** (start screen): your own folders, Jellyfin and Plex.
  - **Add:** *+ Jellyfin* asks for the server's address, then your user name and password, or *Quick Connect*.
    *+ Plex* opens plex.tv in your browser to sign in, and every server of the account appears on the left.
    *My folders* takes any folder with videos; posters are read from `poster.jpg` / `<film>-poster.jpg` beside them.
  - **Browse:** *Continue watching* first, then the libraries; a film or series library has *All*, *Recently added*,
    *Not watched* and *Categories*. A film opens a card with *Continue from …* and *From the start*.
  - **Watch:** the server is told how far you got every 10 seconds and when you stop, so *Continue watching* matches
    its own apps. When the film ends, VeyAmux goes back to the page.
  - **Subtitles and sound:** the buttons next to *Home* in the bottom bar (or the top of the menu) list the sound
    tracks and the subtitles. **S** steps through the subtitles.
  - Sign-ins are kept in VeyAmux's settings (hidden in debug reports) and only ever sent in HTTP headers.
  - **Streaming:** Netflix, Prime Video, Disney+ and HBO Max are listed under *Streaming* on the left. *Sign in* opens
    the service in a window of VeyAmux's browser (the one Xbox Cloud uses, fetched when you ask); *Watch* plays it in
    VeyAmux with its upscaling and processing, steered with the mouse, the touchscreen, the keyboard or the controller.
    Protected films need Widevine: VeyAmux never ships it, but copies the one from your own Chrome, Chromium, Brave or
    Firefox. A streaming service's picture and sound are never recorded, kept for a replay, streamed, sent to OBS or
    screenshotted.
- **Games** (start screen): pick your games folder once.
  - **Systems:** NES and Famicom Disk System, Super Nintendo, Game Boy, Game Boy Color, Game Boy Advance, Virtual
    Boy, Mega Drive / Genesis, Master System, Game Gear, SG-1000, Mega-CD, 32X, Saturn, PC Engine / TurboGrafx-16, PC
    Engine CD, PlayStation, Nintendo 64, Nintendo DS, Dreamcast, PSP, Atari 2600, Atari 7800, Atari Lynx, Neo Geo
    Pocket (Color), WonderSwan (Color) and arcade. On the Nintendo DS the mouse or the touchscreen on the game's
    picture is the DS touchscreen.
  - **Light guns (arcade):** in FinalBurn Neo's gun games, players 1 and 2 become light guns. A PC light gun that
    works as a mouse (Retro Shooter, Sinden, GUN4IR, AimTrak) or the mouse itself aims: the trigger (left button)
    shoots, reload (right button) shoots off screen, **1 / 5** are start / coin (**2 / 6** for player 2). Two guns are
    read from their own devices when `/dev/input` is readable (the `input` group); the gun fired first is player 1.
    *Light guns* and *Crosshair* are in the menu while an arcade game runs. **Light gun games** on the Games page lists
    them by itself: FinalBurn Neo's 175 gun romsets (Operation Wolf, Point Blank, Time Crisis, The House of the Dead,
    Virtua Cop, ...) found in your folder, and any other game once it has been played with a gun. A **Sinden** gun aims by a white border
    around the screen: *Sinden border* (off by default; thin, medium, thick: 1 / 2 / 3 % of the screen, as Sinden's own
    borders) draws it in gun games; play full screen and run Sinden's Linux software. Its joystick mode (`mono-service LightgunMono.exe
    joystick`, what Sinden recommends on the Steam Deck) works too, and there two guns need no `input` group.
  - **Light guns (consoles):** the NES Zapper, Super Scope and Justifier (SNES), Menacer and Justifier (Mega Drive /
    Mega-CD), Light Phaser (Master System), GunCon and Justifier (PlayStation) and the Saturn's Virtua Gun, picked by
    themselves for about 90 known gun games (Duck Hunt, Lethal Enforcers, Time Crisis, Point Blank, Virtua Cop, ...)
    when the emulator offers that gun.
  - **Netplay** (*Netplay* in the game menu): play with a friend over the network. Both run the same game file with
    the same emulator; one hosts (player 1), the other joins with the host's address (player 2). VeyAmux checks that
    it is the same game, picks the delay from the round trip and keeps both games identical (a side that drifts gets
    the host's state again). Over the internet the host forwards TCP port 55435. Light guns, the mouse and touch are
    not sent, so light gun games cannot be played this way. Only play with people you trust.
  - **Emulators:** found or fetched by themselves (libretro cores; your own RetroArch's are used first). Some need
    BIOS files (PlayStation's is optional, Mega-CD, Saturn and PC Engine CD need theirs): put them in the folder
    *BIOS* opens, or anywhere in your games folder.
  - **Playing:** each controller is its own player (up to 4, rumble included); **Select + Start** opens the menu and
    pauses the game. The menu also has run-ahead, rewind, the emulator, the controller layout and the disc.
    **Save slots**: six states, each with a picture of the moment it was saved. The keyboard: arrows, **Z / X** (B / A), **A / S** (Y / X), **Q / W** (L / R),
    **Enter** (Start), **Shift** (Select). Save and load a state with the buttons in the bottom bar, **F2 / F4** or
    the menu; battery saves are kept by themselves.
  - The picture comes with its own pixel aspect, enlarged by a whole number, so *Retro TV*, *pixel-perfect scaling*
    and the upscalers all work on it.
- **What the game really runs at**: the info line shows the measured frame rate and an estimate of the game's own
  rendering resolution, not just the signal. Example: `≈1920×1080 @ 30 fps → 60 fps (Lossless Scaling 2×) · signal 3840×2160 NV12 @ 60 fps`.

### Picture
- **Upscaling** 1.5× / 2× / 3×:
  - **NVIDIA Image Scaling (NIS)**: directional scaling with adaptive sharpening, on any GPU.
  - **SGSR** (default): Qualcomm's Snapdragon Game Super Resolution, edge-adaptive upscaling frame by frame, no
    added latency.
  - **AMD FSR 3.1.6**: temporal upscaling, fed by VeyAmux's own motion estimation. At **Native** it works as
    temporal anti-aliasing (TAA, AMD's "Native AA"): it calms flickering and crawling edges without enlarging the
    picture. Games that already use TAA mostly get softer.
  - **AMD FSR 4**: AMD's AI upscaler (FSR 4.0.2, MIT), also temporal and also usable at **Native** as anti-aliasing.
    The model is a separate add-on that VeyAmux downloads and checks the first time FSR 4 is picked. On RDNA 4 it runs
    AMD's FP8 model on the matrix units (about as fast as FSR 3.1); on other GPUs with Vulkan 1.3 and 8-bit dot
    products (AMD RDNA 2 or newer, NVIDIA Turing or newer, Intel Arc) the heavier INT8 model. The hint in the menu
    shows which one runs.
- **Noise reduction**: *Spatial*, *Temporal* (motion-compensated) or *Both*, in three strengths. It removes grain,
  dithering and compression noise, so *Sharpness* can be raised without sharpening the noise.
- **Anti-flicker**: calms only the pixels that flicker between frames (thin lines, fences, foliage, distant detail) by
  averaging them with the two previous frames along the motion. Everything else is left alone, and it adds no delay.
- **Sharpness**, **anti-aliasing** (FXAA or SMAA), **exposure**, **contrast** and **saturation**.
- **Texture, clarity and dehaze** (from Veyra): texture brings out fine detail, clarity the contrast of mid-sized
  shapes, and dehaze takes away a grey veil. The colours stay as they are.
- **Retro TV**: turns the picture into an old CRT television, with a slightly curved glass screen, rounded corners,
  visible scanlines and red-green-blue phosphor stripes. Five looks, the most used shader presets of the retro
  community, ported from libretro's slang-shaders: **CRT-Geom** (ShaderGlass' `crt-geom` settings), **CRT-Lottes**,
  **CRT-Easymode**, **zfast-CRT** (light, for handhelds) and **LCD** (zfast-LCD, a handheld's pixel grid). Choose 240
  lines (old consoles), 480 lines (PS2 / GameCube era) or the source's own lines.
- **Pixel-perfect scaling** (under Retro TV): the picture is enlarged by a whole number with sharp, square pixels, the
  way emulators do it, instead of being stretched soft. With *Game pixels* (*Auto*, 240p or 480p) VeyAmux first finds the
  retro game's own pixel grid inside the capture signal (a 320×240 game in a 1080p signal), so every game pixel becomes
  an exact, even block on screen.

<p align="center">
  <img src="docs/images/retro-tv.png" width="800" alt="The same picture without and with Retro TV: curved glass, rounded corners and scanlines">
</p>

### Frame generation
- **Lossless Scaling** *Auto*, *Fixed 2×*, *3×* and *4×* (a 30 fps game at 120) through lsfg-vk, for VeyAmux's window only. VeyAmux finds Lossless
  Scaling in all Steam libraries (Flatpak included), writes its own lsfg-vk profile and leaves your other lsfg-vk
  settings alone. It has a *performance mode* and an automatic flow scale. If VRR (Adaptive Sync) is on in KDE,
  VeyAmux warns you: lsfg-vk 2 needs a fixed refresh to space its frames evenly.
- **VeyAmux 2× to 4× (free, the default)**: VeyAmux's own frame generation (open source, any Vulkan GPU, capture
  cards and every other source). The motion is found from the pictures alone, per pixel; 3× and 4× share one motion
  estimate and come down by themselves to what the screen shows. About 3 ms per generated 4K frame on an RX 9070 XT,
  2.5× less than the AMD FSR 3.1.6 frame generation it replaced in 2.5 (see [New in 2.5](#new-in-25)). The real frame is
  shown half a frame later (two thirds / three quarters at 3× / 4×). When the frames fill the screen's refreshes (30 fps × 4
  on 120 Hz) each gets one refresh, with VSync; otherwise VeyAmux's own clock spaces them. *Lock the HUD* keeps still text, maps and gauges from
  warping in the generated frames. **Protected areas** (up to four, drawn on the picture or picked from the corners
  and a bottom strip) keep the real frame there, for a minimap, health bars or subtitles that the HUD lock does not
  catch. It sits next to the Lossless Scaling modes, so you can switch between them.
- **Smarter input**: a 30 fps game in a 60 Hz signal repeats every picture. VeyAmux drops the repeats, so frame
  generation turns 30 distinct frames into smooth 60. Every pixel of the picture is compared, so even a small movement
  seen from a still camera counts as a new frame and is not thrown away.
- **Screen check**: if frame generation asks for more frames than the screen shows (30 fps × 3 on a 60 Hz screen),
  VeyAmux says so and what to change.
- **Even out frame pacing** (optional): many games locked to 30 fps show their pictures 17/50 ms apart instead of 33/33,
  and frame generation keeps that judder. VeyAmux moves each picture to an even rhythm first. It holds a picture only
  as long as the rhythm needs (about half a refresh plus decoding), and F3 shows the hold.
- **Screen-aware pause**: when the game is already about as fast as the screen (120 fps on a 120 Hz screen), VeyAmux's
  frame generation pauses, since the extra frames could not be shown and would only add latency. On a 240 Hz screen a
  120 fps signal is doubled to 240 fps.
- **VRR mode**: with frame generation off, VeyAmux shows the game's own frames at an even pace (e.g. 45 fps), so a VRR
  display can follow the game.

### Sharp in any window size
The finished picture is resampled to exactly the pixels it covers in the window (Catmull-Rom, wider when shrinking), so
it is drawn 1:1 instead of being stretched bilinearly: sharper when enlarged, no crawling lines when shrunk.

### HDR
- **HDR capture (P010)** and **HDR video files** (HDR10 / PQ and HLG) are tone-mapped properly for an SDR screen (BT.2390,
  Veyra's own HDR functions) instead of looking washed out. You set the source's peak brightness to match the game's
  HDR calibration.
- **HDR output** (experimental): on an HDR desktop (KDE Plasma 6, GNOME 48 or newer), VeyAmux sends real HDR10 or scRGB
  to the screen, with the full BT.2020 colours and highlights up to the screen's peak brightness, which it reads
  automatically from the screen (EDID). Recordings, screenshots and OBS still get normal SDR.

### Sound
- **Sound output**: pick any output (TV, headset, speakers, virtual surround). It switches while playing.
- **Sound from the source**: a live spectrum shows whether sound is coming in from the card or file at all.
- **Mute for you, not for your viewers**: mute (**M**) and the volume only affect your speakers. Recordings, replays and
  the live stream always get the sound.
- **Even out loudness**, **audio delay** (−300 … +300 ms, to match the processed picture), and low-latency pass-through
  of the capture card's sound (5 ms blocks).
- **Measure A/V sync**: play an A/V sync test video (a white flash with a beep each second) on the console or PC, and
  VeyAmux measures when the flash is shown and the beep is heard, and offers the audio delay that evens it out.

### Record, replay and stream
- **Instant replay** keeps the last 30, 60 or 120 seconds. **F9** saves them, **F10** records, and **F12** takes a
  screenshot.
- **Live streaming** to **Twitch**, **YouTube** or your own RTMP server at 3500, 6000 or 8000 kbps, without OBS. The
  replay and recordings keep running at the same time.
- Everything is the finished, enhanced picture with the sound, encoded on the graphics card (VA-API HEVC / H.264 on
  AMD and Intel, NVENC on NVIDIA), so the display does not slow down.
- **Microphone** (*Record*): your voice as a commentary in recordings, the replay and the stream, never through your
  speakers, with **noise suppression** (RNNoise) that takes away fans, keyboards and hum. It listens only while
  something records, keeps a replay or streams.
- **Webcam** (*Record*): your camera in a corner of recordings, the replay and the stream (four corners, three sizes),
  not on your own screen. The camera only runs while one of those is on.
- **Frame generation in recordings**: with VeyAmux's own frame generation the recording gets the in-between frames
  too, so it is as smooth as the screen (*Record the generated frames*).
- **GPU-direct recording** (experimental): the hardware encoder (VA-API) reads the picture straight from graphics
  memory, with no copies through the processor; if the driver does not allow it, VeyAmux copies as before.
- **Safe recordings**: a recording reaches the disk about every second while it runs, so a crash or a full disk loses
  at most the last second. When it ends it becomes an ordinary MP4 that every player and editor can seek in, and a
  recording that was cut off is repaired the next time VeyAmux starts.
- **OBS browser source**: VeyAmux can also hand its finished picture to OBS.

### Everyday use
- **Profiles**: save the picture settings under a name and switch with **1–9**. Bind a profile to a capture signal, and
  it is applied automatically.
- **Frame-time overlay** (**F3**): a graph with fps, 1 % low, jitter and the delay inside VeyAmux.
- **AMD Anti-Lag / NVIDIA Reflex** (*Display*): starts each frame as late as it can and still be on time. It only
  helps when the graphics card is nearly full, so it is off by default (see [Latency](#latency)).
- **Add to Steam**: VeyAmux becomes a non-Steam game that starts fullscreen on the last source, also from Big Picture
  and Bazzite's Game Mode. VeyAmux closes Steam by itself, adds the shortcut with cover art, a background and a logo
  for the library, and starts Steam again.
- **Add to the application menu** (*System*): VeyAmux puts itself in the desktop's application menu (KDE, GNOME, the
  Steam Deck's desktop mode) with the AppImage's own path, and the entry follows the AppImage if you move it. Gear
  Lever does the same.
- **Start when the capture card is plugged in**: a small background helper opens VeyAmux fullscreen as soon as the card
  appears.
- **Game controller in the menu**: hold **Select + Start** (or the **Guide / PS** button for half a second) to open and
  close the menu. While it is open, the controller only steers the menu (the game gets nothing): the D-pad or left
  stick moves, **A** chooses, left/right change a slider, **LB / RB** switch between the tabs and **B** closes. Xbox,
  PlayStation, Switch and most other controllers work.
- **Typing with a controller**: under Steam (Game Mode, Big Picture, a Steam Deck or another handheld) **X** puts the
  nearest text field in focus and opens Steam's own on-screen keyboard, always at the bottom of the screen. What you
  type shows in a line at the top of the screen, above the keyboard.
- **Turn off what you do not use**: *System → On the start screen* hides Capture card, Remote Play, Games, Media or the
  demo (no capture card, no films, ...).
- **Steam Deck and touchscreens**: on the Deck, Select + Start are the **View (⧉)** and **Menu (☰)** buttons. The menu
  can also be opened without them: a tap on the touchscreen shows the controls with the menu button (a tap does not
  pause), and the right touchpad works as a mouse. On handhelds (Steam Deck, ROG Ally, Legion Go and other screens
  under about 10") and in small windows the menu fills the whole window at a readable size and scrolls; **✕** in the
  corner closes it.

  <p align="center">
    <img src="docs/images/handheld-menu.jpg" width="640" alt="VeyAmux's menu on a 1280×800 handheld screen: it fills the screen with the six tabs at the top, large controls and a close button in the corner">
    <br><sub>The menu on a 1280×800 handheld screen (Steam Deck size).</sub>
  </p>
- **Quit VeyAmux**: the power button on the start screen, at the top of the menu (*Quit VeyAmux* on the *System* tab,
  for the controller) or in the bottom bar next to home. What plays is closed the usual way first (a film's place goes
  back to the server, a stream is ended on its service).
- **The mouse pointer** hides with the controls while something plays, in a window too; moving the mouse brings both
  back.
- **The bottom bar** while something plays follows the theme (colours, icons, Retro's grey panel and pixel font), and
  on handhelds and small screens its buttons are about half again as big, for a finger.
- **The screen stays on** while a capture card, Remote Play, a game or a film (not paused) plays, even with only a
  controller in hand: no blanking, lock or sleep (*System → Keep the screen on while something plays*).
- **Updates from inside the app**: VeyAmux looks for a new version on GitHub (at most twice a day, or when you ask).
  One click downloads it, checks it against the release's checksum and puts it in place of the AppImage; it starts at
  the next restart. Gear Lever and AppImageUpdate still work too.
- **Check my setup** (System tab): looks at what is running and says what costs sharpness, smoothness or sound, each
  with one button that fixes it. A **performance report** can be copied for bug reports.
- **Four themes**, chosen on the start screen, and the logo changes with them. Each has a **moving start screen**
  that runs only there and stops as soon as anything plays (*System → Moving background on the start screen* turns it off):
  - **Vice**: violet with a pink-to-orange sunset gradient; behind the start screen, a neon street on a
    rainy night: a full moon behind the clouds, palms in the wind, and signs mirrored in the flooded road.
  - **Code**: black with terminal green and monospace text; walls of falling katakana behind.
  - **Inferno**: near-black with blood red, ember orange and classical capitals; bowls of fire and a river of lava behind.
  - **Retro**: 8-bit console greys and red, square buttons with a hard edge, and a pixel font; beige console plastic
    with a power LED that blinks now and then.
- **Start music**: "Nexus 3" by 8BiTw0LF fades in on the start screen at a low volume and pauses whenever anything
  plays. Each theme has its own style of it: the original in Vice, cyberpunk in Code, an orchestra in Inferno and an
  8-bit and 16-bit chiptune in Retro. Change the theme, and the tune goes on in the new style from where it is. The note button on the start screen and *System → Start music* turn it off, and the choice is kept.
- **Eight languages**: English, Danish, German, Spanish, French, Swedish, Norwegian (Bokmål) and Russian, chosen from
  the system or on the start screen.
- **The menu** has six tabs: Picture, Frame generation, Display, Sound, Record and System.

## Latency

Measured on an AMD RX 9070 XT with a 3840×2160 NV12 capture, noise reduction (*Both*) and 2× upscaling, VeyAmux needs:
- **under 1 ms of CPU work** per frame,
- **about 7 ms of GPU work** per frame.

The menu and F3 show the delay, the time from the capture driver's timestamp until the picture is finished. Most of
it is not processing:
- **USB:** a 4K NV12 picture is about 12 MB. At 30 fps it fills the USB link, so each picture takes about 30 ms to
  arrive, and that counts in the delay. **1080p NV12** takes about 8 ms, and VeyAmux can upscale it again.
  **4K MJPEG** arrives quickly but has to be decoded (about 8 ms on the graphics card), and it is a little softer.
  *Find the best signal* in the capture dialog measures all three on your machine.
- **Even out frame pacing** adds only what the rhythm needs. F3 shows the hold in ms.

**All the way to the screen** (VeyAmux Debug's *Measure to the screen*, VK_KHR_present_wait): on the RX 9070 XT with
VSync and Lossless Scaling, a picture reached the screen **about 2 ms after VeyAmux finished it**: about 20 ms from
the capture timestamp for a 4K NV12 signal, and **8 ms for 1080p NV12 upscaled 2× with SGSR** (11.7 ms with FSR 4).
The quickest way to less delay is a 1080p signal upscaled by VeyAmux, not Anti-Lag: with the graphics card not full
there is no queue for it to shorten.

Since 2.7, VeyAmux's own frame generation uses VSync too, which can add a little delay. If the least delay matters more to
you than even motion, start VeyAmux with `VEYAMUX_VSYNC=0`, or turn frame generation off.

The capture card, Lossless Scaling and the display add their own latency on top, as with any capture setup.

## Installation

### 1. VeyAmux

**Steam Deck, Steam Machine and other SteamOS or Bazzite PCs (the easy way):** in desktop mode, download
**[VeyAmux-Installer.desktop](https://github.com/8BiTw0LF/VeyAmux/releases/latest/download/VeyAmux-Installer.desktop)**
and open it (in Dolphin: double-click, then *Execute* or *Continue*). A terminal shows it downloading the newest
VeyAmux into `~/Applications` and checking it against the release's checksum. VeyAmux then starts and puts itself in
the application menu and in your Steam library (Steam restarts once), so it is in Game Mode too. Run the installer
again any time to fetch the newest version; VeyAmux also updates itself.

**By hand:** download `VeyAmux-x86_64.AppImage` from **[Releases](https://github.com/8BiTw0LF/VeyAmux/releases/latest)**, make it
executable and start it:

```sh
chmod +x VeyAmux-x86_64.AppImage
./VeyAmux-x86_64.AppImage
```

VeyAmux updates itself: when a new version is out, it offers it on the start screen and under *System*. You can
also install it with **[Gear Lever](https://flathub.org/apps/it.mijorus.gearlever)**.

The AppImage contains everything it needs (Qt, FFmpeg, shaders), and nothing is installed on the system. If FUSE is
missing, use `APPIMAGE_EXTRACT_AND_RUN=1 ./VeyAmux-x86_64.AppImage`.

Press **C** (or **Capture**) to choose a capture card, window or screen. Press **P** (or ✨) for the menu.

### 2. Lossless Scaling (only for its frame generation)

1. Buy and install **[Lossless Scaling](https://store.steampowered.com/app/993090/Lossless_Scaling/)** on Steam. You
   do not need to start it.
2. Choose the **lsfg-vk** branch: Steam → *Library* → right-click *Lossless Scaling* → *Properties* → *Betas* →
   **lsfg-vk**, and let Steam update. (lsfg-vk 2 needs `lsfg-vk.dll` from that branch. The default branch only has
   `Lossless.dll`, and VeyAmux will tell you so.)

### 3. lsfg-vk 2 (only for Lossless Scaling)

The official guide is at **[lsfg-vk.dev](https://lsfg-vk.dev/docs/installation/)**.

**Automatic:** if VeyAmux finds an older lsfg-vk (1.x), it downloads the official lsfg-vk 2 build from
builds.lsfg-vk.dev and unpacks it into `~/.local` (checked against a known SHA-256). The old lsfg-vk 1 files in your
home folder are moved to `~/.local/share/VeyAmux/lsfg-vk-1-backup/`. The menu also has an **Install lsfg-vk 2** button.
An lsfg-vk 1 installed as a system package must be removed with the package manager first. To turn the automatic
install off: `VEYAMUX_LSFG_AUTOINSTALL=0`.

**By hand on Bazzite, SteamOS, Fedora Atomic and others without a package** (installs into your home folder):

```sh
# download the latest .tar.xz from https://builds.lsfg-vk.dev, then:
tar -xvf lsfg-vk-*.tar.xz -C ~/.local
~/.local/bin/lsfg-vk-cli healthcheck
```

**Arch Linux** (AUR): `yay -S lsfg-vk`

You don't need lsfg-vk's own UI or profiles. VeyAmux writes its own profile (`~/.config/VeyAmux/lsfg-vk.toml`). Remove
an old lsfg-vk 1.x first.

### 4. Turn on frame generation

VeyAmux's own frame generation (**2× to 4×** under *VeyAmux*) is on from the start. To use Lossless Scaling instead, open
the menu (**P**) and under *Frame generation* choose **Auto** or **Fixed 2×**, **3×** or **4×**. If
the menu shows *Restart now*, press it. With Lossless Scaling, the status box should say **"Active through lsfg-vk"**.

**Refresh rate:** lsfg-vk has no frame pacing, so set the display to the result. 60 fps × 2 = 120 fps needs a 120 Hz
display. Turn VRR / adaptive sync off for VeyAmux.

## Troubleshooting

| Problem | Solution |
|---|---|
| Lossless Scaling was not found | Install it through Steam (step 2). If it is somewhere unusual, use *Choose folder…* in the menu. |
| "Only Lossless.dll was found" | Choose the **lsfg-vk** branch in Steam (step 2). |
| "lsfg-vk is not installed" or an old 1.x | Press *Install lsfg-vk 2* in the menu, or install it by hand (step 3) and run `lsfg-vk-cli healthcheck`. |
| Frame generation turned off after a crash | Press *Try again* in the menu. To start without lsfg-vk: `VEYAMUX_LSFG=0 ./VeyAmux-x86_64.AppImage` |
| Motion does not look smoother | The display's refresh rate must match (see step 4). Log: `~/.config/VeyAmux/lsfg-vk.log` |
| A lot of ghosting with Lossless Scaling | Update to 2.7. Choose *LSFG 4.0* and *Motion detail* 100 %, turn off *Anti-flicker* and temporal *Noise reduction* (they mix in the pictures before), and use NIS or SGSR for upscaling. With a 30 fps game, turn on *Even out frame pacing*. |
| VeyAmux's own frame generation is not smooth | Restart VeyAmux with frame generation on (it then uses VSync), and pick the multiplier that fills your screen: 4× for 30 fps on 120 Hz, 2× for 60 fps. |
| The corners look torn when the camera turns, with Lossless Scaling | Lossless Scaling has to guess what is just coming into the picture, more so from 30 fps. Choose **VeyAmux** 4× under Frame generation instead: it handles the edges since 2.7. |
| Lossless Scaling stutters or the picture seems to come and go | Turn VRR off (KDE: *Display & Monitor → Adaptive sync: Never*); VeyAmux warns when it is on. With a game locked to 30 fps, also turn on *Even out frame pacing*. |
| Frame generation stops a few seconds after the mouse stops (Steam Big Picture / SteamOS) | Fixed in 1.8: VeyAmux keeps the pointer alive in gamescope while frame generation runs. To turn it off: `VEYAMUX_GAMESCOPE_KEEPALIVE=0`. |
| The delay is high with 4K NV12 | Mostly USB transfer, see [Latency](#latency). Choose 1080p NV12 for the least delay, or run *Find the best signal* under Capture (C). |
| "Device or resource busy" | Another program (or a hung VeyAmux) uses the capture card. VeyAmux retries for 5 seconds and shows which program holds it. |
| No 4K @ 60 HDR mode | Many cards only send HDR (P010) at 4K30 or 1440p60 over USB. Use 4K60 NV12 (SDR), 1440p60 P010 with upscaling, or 4K30 P010 with frame generation. |
| HDR games look washed out | Choose a **P010 (HDR)** mode under Capture (C), and set *HDR capture: source peak brightness* to the game's HDR calibration. |
| No window with native Wayland (`QT_QPA_PLATFORM=wayland`), only sound | Fixed in 2.6.1: the AppImage has Qt's Wayland plugins. VeyAmux uses XWayland on Wayland by default (the tested path); `VEYAMUX_WAYLAND=1` asks for native Wayland, `--reset-ui` tests the graphics path again. |
| HDR output says "no HDR swapchain" | Turn on HDR for the display (KDE: *Display & Monitor → High Dynamic Range*) and restart VeyAmux. On Bazzite, also set `ENABLE_HDR_WSI=1`. |
| *Window or screen* is missing or does nothing | It needs a Wayland desktop with xdg-desktop-portal and PipeWire (standard on KDE Plasma and GNOME). |
| "Sound from the source" says *No sound* | Choose the capture card's audio under Capture (C). With a window or screen, the program plays its own sound. |
| Stutter in games below 60 fps (no frame generation) | *Frame generation → Off → VRR* (restart), turn on *Adaptive sync* in the display settings, and run fullscreen. |
| Recording says "no usable video encoder" | AMD / Intel: VA-API needs the Mesa VA driver (`vainfo` should list HEVC / H.264 *EncSlice*); Bazzite has it. NVIDIA: NVENC needs NVIDIA's own driver. |
| Lossless Scaling's extra frames are missing in OBS | The browser source gets the picture *before* lsfg-vk. Capture the VeyAmux window with OBS's *Screen Capture (PipeWire)* instead. |

## VeyAmux Debug (test build)

**[VeyAmux Debug](https://github.com/8BiTw0LF/VeyAmux/releases/tag/debug-build)** is a test build that is made after
every change. Use it to try new things before a release and to send bug reports that show what went wrong on your
hardware. It runs next to VeyAmux and does not touch it:
- **Own settings** (`~/.config/VeyAmux/VeyAmux-Debug.conf`), copied from VeyAmux the first time, and its own Steam
  shortcut. It updates itself from the debug channel.
- **Menu → Debug:**
  - **Full report:** one Markdown file in `~/Documents/VeyAmux reports` with everything a bug report needs. It
    covers the machine, the graphics driver and Vulkan, the displays (refresh, VRR, HDR), the source and every
    capture card mode, sound and Lossless Scaling. It also has frame timing (capture → pacer → renderer → drawing),
    the settings, the log and earlier crashes. The stream key and the PlayStation keys are hidden. *Report on GitHub*
    opens a new issue to drag the file into.
  - **Benchmark:** runs the live picture through up to 35 settings in about 4 minutes. It covers picture, noise
    reduction, motion, upscaling, frame generation and frame pacing. For each one it measures the GPU time of every
    stage, frame rate, jitter, delay, CPU per thread and memory. It prepares every pass first and measures a step
    again if it looks wrong. On a 4K card, the upscaling runs on the card's 1080p mode. The result is saved as a CSV
    file and goes into the report. FSR 4 is measured with both its FP8 and INT8 model where the GPU has both, and
    AMD Anti-Lag / NVIDIA Reflex off and on.
  - **GPU hardware counters** (VK_KHR_performance_query, e.g. RADV on RDNA 4): busy time, memory traffic, cache hits
    and instructions per frame, in the report and as a column of the benchmark.
  - **Measure to the screen:** waits for each picture's present to complete (VK_KHR_present_wait, through VeyAmux's
    own small Vulkan layer), so the benchmark's *to screen* column includes the swapchain, VSync and what Anti-Lag or
    Reflex change.
  - **Test switches:** turn parts of VeyAmux on or off (the old drawing path, copied capture, the older repeat
    detection, the gamescope keep-alive and others) to find out what causes a problem.
- **A log file** (`~/.local/share/VeyAmux/VeyAmux-Debug/debug/`, the last ten runs, FFmpeg's warnings included) and
  **a crash backtrace** when it crashes. Both go into the next report. The AppImage carries debug symbols.

## Keyboard shortcuts

**Space** play/pause · **←/→** ±5 s (Shift ±30 s) · **↑/↓** volume · **F** fullscreen · **E** enhancement on/off ·
**P** menu · **M** mute (your speakers only) · **O** open file · **C** capture · **F3** frame-time overlay ·
**1–9** profiles · **F6** clip marker · **F9** save replay · **F10** record · **F12** screenshot · **S** subtitles ·
**Home** back to the start screen or the page the film or game came from

**Games:** arrows · **Z / X** B / A · **A / S** Y / X · **Q / W** L / R · **Enter** Start · **Shift** Select · **F2** save state
· **F4** load state · **Backspace** (held) rewind · **L2** (held, consoles without L2) rewind

**Controller:** **Select + Start** (or hold **Guide**) menu · **D-pad / stick** move · **A** choose · **B** close ·
**LB / RB** menu tabs · **X** Steam's keyboard on a text field (under Steam)

**Demo:** **W A S D** swim · **Q / E** down / up · **Shift** faster · drag with the mouse to look · **1–6** viewpoints ·
controller sticks, triggers and **Y**

## Command line

| Option | What it does |
|---|---|
| `--capture /dev/video0` | Start on that capture card. |
| `--capture last` | Start on the last source (the card, even under a new `/dev/videoN`, or the last shared window). |
| `--capture screencast` | Open the desktop's share dialog for a window or screen. |
| `--capture demo:60` | Start the built-in demo (`demo:30` for 30 fps, `demo:60:720` for 720p). |
| `--fullscreen` | Start fullscreen. |
| `--panel` / `--dialog` | Start with the menu or the Capture dialog open. |
| `--reset-ui` | Test the graphics path again (after a driver or desktop change). |

Environment variables and technical details (in Danish): [docs/TEKNISK.md](docs/TEKNISK.md).

## About the Linux port

VeyAmux is a standalone Linux version (Vulkan, Qt 6 / QML, FFmpeg) of Veyra-NRVideo by Likely7 (Windows, D3D12 / C#).
Veyra's original HLSL shaders are reused, compiled to SPIR-V. Built for Linux:
- **Capture:** the low-latency capture path (V4L2 straight into the UI's Vulkan frame, with format conversion on the
  GPU), the content measurement (real frame rate and rendering resolution), and the window and screen source (portal
  and PipeWire).
- **Processing:** NIS, FSR 3.1.6 and FSR 4 upscaling with VeyAmux's own motion estimation, noise reduction, VeyAmux's
  own frame generation (2× to 4×), HDR output and Retro TV.
- **Output:** recording, replay and streaming, and the Lossless Scaling integration.

Not possible on Linux: DLSS and other NVIDIA-only features, and Veyra's "AMD NR" (it
runs NVIDIA's DLSS network through Windows HIP).

## Building from source

```sh
sudo apt install cmake ninja-build g++ pkg-config patchelf file python3 glslang-tools qt6-base-dev qt6-declarative-dev \
  qt6-svg-dev qt6-wayland libvulkan-dev libavformat-dev libavcodec-dev libavutil-dev libswscale-dev libswresample-dev \
  libpulse-dev libva-dev libpipewire-0.3-dev libarchive-dev libssl-dev libcurl4-openssl-dev libjson-c-dev \
  libminiupnpc-dev libevent-dev libopus-dev zlib1g-dev python3-cryptography qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-layouts \
  qml6-module-qtqml-workerscript qt6-shader-baker zsync
./scripts/build-appimage.sh          # -> dist/VeyAmux-x86_64.AppImage
```

`scripts/fetch-tools.sh` downloads DXC (HLSL → SPIR-V), wgpu-native (for the demo), linuxdeploy and appimagetool
(Ubuntu 24.04 package names above).

## License and credits

- VeyAmux is licensed under **GPL-3.0**, like [Veyra-NRVideo](https://github.com/Likely7/Veyra-NRVideo) by Likely7,
  which it is built on (shaders and processing design). Because the program includes chiaki-ng's library
  (AGPL-3.0), the VeyAmux program as distributed is covered by the **AGPL-3.0**.
- **PlayStation Remote Play:** [chiaki-ng](https://github.com/streetpea/chiaki-ng) v1.10.1 protocol library (AGPL-3.0
  with OpenSSL exception), with nanopb (zlib) and jerasure / gf-complete (BSD).
- **Remote Play from a PC, GeForce NOW and Xbox Cloud:**
  [moonlight-common-c](https://github.com/moonlight-stream/moonlight-common-c) (GPL-3.0, with enet and nanors, MIT);
  the header of [OpenNOW](https://github.com/OpenCloudGaming/OpenNOW)'s streamer (MIT; the GeForce NOW add-on is built
  from OpenNOW's sources and downloaded separately); [Better xCloud](https://github.com/redphx/better-xcloud) by redphx
  (MIT). [ungoogled-chromium](https://github.com/ungoogled-software/ungoogled-chromium) is not part of VeyAmux: your
  VeyAmux downloads its official portable build when you ask for it. GeForce NOW is NVIDIA's and Xbox Cloud Gaming is
  Microsoft's; VeyAmux is not made or endorsed by Sony, Microsoft or NVIDIA.
- **Third-party code:**
  - AMD FidelityFX SDK 1.1.4 + FSR 3.1.6 effect code from SDK 2.4.0 (MIT): FSR 3.1.6 upscaling and TAA, and the
    optical flow VeyAmux's frame generation uses
  - [PS5 MihawkGen](https://github.com/mihawk-99/PS5_MihawkGen) by Mihawk (GPL-3.0-or-later): its small neural frame
    generation network, which runs beside VeyAmux's own frame generation (the default since 2.5.1)
  - NVIDIA Image Scaling SDK (MIT)
  - CRT-Geom by cgwg, Themaister and DOLLS (GPL-2.0+), as used in [ShaderGlass](https://github.com/mausimus/ShaderGlass);
    CRT-Lottes (Timothy Lottes, public domain), CRT-Easymode (EasyMode, GPL) and zfast-CRT / zfast-LCD (GPL-2.0+)
    from [libretro's slang-shaders](https://github.com/libretro/slang-shaders)
  - [RNNoise](https://github.com/xiph/rnnoise) (BSD-3-Clause): the microphone's noise suppression
  - Qt 6 and FFmpeg (LGPL)
  - PipeWire headers (MIT)
  - Press Start 2P and Cinzel fonts, and characters drawn from Noto Sans CJK for the Code theme (SIL OFL 1.1)
  - SPIRV-Reflect (Apache-2.0)
  - [Abyssal Garden](https://github.com/Noniv/abyssal-garden) by Maksymilian Dendura (MIT): the demo scene, ported from
    JavaScript to C++
  - [wgpu-native](https://github.com/gfx-rs/wgpu-native) (MIT / Apache-2.0)
  - [curl](https://curl.se) 8.11.1 (curl licence), built in for Remote Play over the internet (WebSockets)
  - The [libretro](https://www.libretro.com) API header (MIT), [rcheevos](https://github.com/RetroAchievements/rcheevos)
    (RetroAchievements, MIT), Inter (SIL OFL 1.1, Steam artwork) and libarchive (BSD). The emulators (libretro cores)
    are **not** part of VeyAmux: they are your RetroArch's or fetched from libretro's build server, under their own
    licences. Box art comes from [libretro-thumbnails](https://github.com/libretro-thumbnails).

  See [THIRD_PARTY_NOTICES_LINUX.md](THIRD_PARTY_NOTICES_LINUX.md).
- The start music "Nexus 3" is by 8BiTw0LF, as is the Vice theme's start screen picture up to 2.7. Its styles for Code,
  Inferno and Retro are arranged by `tools/music`; the orchestra plays the FluidR3 GM soundfont by Frank Wen (MIT).
- [lsfg-vk](https://lsfg-vk.dev) and [Lossless Scaling](https://store.steampowered.com/app/993090/Lossless_Scaling/) are
  **not** part of VeyAmux. No code, shaders or DLLs from them are copied or distributed.
