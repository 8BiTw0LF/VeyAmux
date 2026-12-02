## VeyAmux-V.2.4.1

- **Quit VeyAmux** without going through Steam: a power button on the start screen, at the top of the menu (and
  *Quit VeyAmux* on its *System* tab, for the controller) and in the bottom bar next to the home button. What plays is
  closed the usual way first: a film's place goes back to Jellyfin or Plex, a stream is ended on its service, and a
  game is kept for *Continue*.
- **The mouse pointer hides by itself** while something plays, together with the controls, in a window too. Moving
  the mouse brings both back, so there is no need to drag the pointer off the picture any more.
- **The bottom bar follows the theme:** Vice fades into violet, Code into black with green icons, Inferno into ember
  dark with warm icons, and Retro is a grey console panel with a hard edge and the pixel font. The icons take the
  theme's colour everywhere.
- **Add to the application menu** (*System*, under Steam): VeyAmux puts itself in the desktop's application menu (KDE,
  GNOME, the Steam Deck's desktop mode) with the AppImage's own path and its icon, and the entry follows the AppImage
  if it is moved. The same button removes it again. An entry made by Gear Lever counts too.
- **One-click install for the Steam Deck and Steam Machine:** `VeyAmux-Installer.desktop` (below) downloads the newest
  VeyAmux into `~/Applications`, checks it against the release's checksum, and VeyAmux then adds itself to the
  application menu and to Steam. Open it in desktop mode.
- **Larger on handhelds:** the bottom bar's buttons, sliders and times are about half again as big on the Steam Deck,
  Legion Go and other handhelds (and in small windows), so they are easy to hit with a finger.

Everything new in 2.4 (PlayStation over the internet, streaming services, moving start screens and more) is in the
[2.4 release notes](https://github.com/8BiTw0LF/VeyAmux/releases/tag/VeyAmux-V.2.4).

### Download
Already on 1.6 or newer? VeyAmux offers the update by itself (on the start screen and under *System*). Otherwise,
download `VeyAmux-x86_64.AppImage` below, make it executable (`chmod +x`) and run it.

VeyAmux includes no emulators, BIOS files or games: the emulators are your RetroArch's or libretro's own builds, under
their own licences. Lossless Scaling frame generation still needs your own copy of Lossless Scaling (Steam) and
lsfg-vk. FSR 4 is AMD's (MIT); the add-on is an unofficial build and not from AMD. The GeForce NOW add-on is built
from OpenNOW's sources, and ungoogled-chromium is its own project's official build: neither is part of the AppImage.
Widevine is never included. GeForce NOW is NVIDIA's, Xbox Cloud Gaming is Microsoft's, Remote Play is Sony's, and
Netflix, Prime Video, Disney+ and HBO Max belong to their companies; VeyAmux is not made or endorsed by any of them.
