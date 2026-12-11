#!/usr/bin/env bash
# Builds VeyAmux-x86_64.AppImage, or with VEYAMUX_FLAVOR=debug VeyAmux-Debug-x86_64.AppImage (debug symbols, log file,
# crash backtraces, report, benchmark; own settings and update channel; VEYAMUX_BUILD_NUMBER numbers it).
# Needs (Ubuntu 24.04 names): cmake ninja-build g++ pkg-config qt6-base-dev qt6-declarative-dev qt6-svg-dev
#   qt6-wayland libvulkan-dev libavformat-dev libavcodec-dev libavutil-dev libswscale-dev libswresample-dev
#   libpulse-dev libva-dev qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-layouts patchelf file
#   libssl-dev libcurl4-openssl-dev libjson-c-dev libminiupnpc-dev libevent-dev libopus-dev  (PlayStation Remote Play)
#   python3 glslang-tools  (AMD FidelityFX shader generation)  qt6-shader-baker (qsb, HDR output shaders)  zsync (zsyncmake)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$(realpath -m "${BUILD_DIR:-$ROOT/build}")"; APPDIR="$BUILD/AppDir"; OUT="$(realpath -m "${OUT_DIR:-$ROOT/dist}")"
"$ROOT/scripts/fetch-tools.sh"
T="$ROOT/.tools"; export APPIMAGE_EXTRACT_AND_RUN=1 NO_STRIP=1   # works without FUSE (containers/CI)

FLAVOR="${VEYAMUX_FLAVOR:-release}"
if [ "$FLAVOR" = debug ]; then
  NAME="VeyAmux-Debug-x86_64.AppImage"
  CFG=(-DCMAKE_BUILD_TYPE=RelWithDebInfo -DVEYAMUX_DEBUG_BUILD=ON -DVEYAMUX_BUILD_NUMBER="${VEYAMUX_BUILD_NUMBER:-0}")
  DEFAULT_UPDATE="gh-releases-zsync|8BiTw0LF|VeyAmux|debug-build|$NAME.zsync"
else
  NAME="VeyAmux-x86_64.AppImage"
  CFG=(-DCMAKE_BUILD_TYPE=Release -DVEYAMUX_DEBUG_BUILD=OFF)
  DEFAULT_UPDATE="gh-releases-zsync|8BiTw0LF|VeyAmux|latest|$NAME.zsync"
fi
cmake -G Ninja -S "$ROOT" -B "$BUILD" "${CFG[@]}" -DCMAKE_INSTALL_PREFIX=/usr -DVEYAMUX_DXC_ROOT="$T/dxc"
cmake --build "$BUILD"
rm -rf "$APPDIR"; DESTDIR="$APPDIR" cmake --install "$BUILD"
DESKTOP="$APPDIR/usr/share/applications/veyamux.desktop"
if [ "$FLAVOR" = debug ]; then
  # VeyAmux Debug is its own app on the desktop: its own .desktop file whose StartupWMClass is its window's app id
  # (veyamux-debug, main.cpp). With the same file as VeyAmux (StartupWMClass=veyamux) a taskbar pin of VeyAmux
  # could open VeyAmux Debug, and Debug's own windows matched no entry.
  mv "$DESKTOP" "$APPDIR/usr/share/applications/veyamux-debug.desktop"
  DESKTOP="$APPDIR/usr/share/applications/veyamux-debug.desktop"
  sed -i -e 's/^Name=VeyAmux$/Name=VeyAmux Debug/' -e 's/^StartupWMClass=veyamux$/StartupWMClass=veyamux-debug/' "$DESKTOP"
  rm -f "$APPDIR"/usr/share/metainfo/veyamux.metainfo.xml   # (VeyAmux's, which names veyamux.desktop)
  grep -q '^StartupWMClass=veyamux-debug$' "$DESKTOP" && grep -q '^Name=VeyAmux Debug$' "$DESKTOP"
fi

QMAKE="$(command -v qmake6 || echo /usr/lib/qt6/bin/qmake6)"; export QMAKE
export QML_SOURCES_PATHS="$ROOT/qml"
export EXTRA_PLATFORM_PLUGINS="libqwayland-generic.so;libqwayland-egl.so"
export EXTRA_QT_PLUGINS="svg;wayland-decoration-client;wayland-graphics-integration-client;wayland-shell-integration;platforminputcontexts;xcbglintegrations"
export PATH="$T/appimage:$PATH"

# The Wayland client's own plugins (linuxdeploy's Qt plugin does not take them from EXTRA_QT_PLUGINS): without a shell
# integration a native Wayland window never appears (HDR output uses native Wayland). Only the client's: xdg-shell,
# the EGL buffer integration and the default decorations.
QTPLUG="$("$QMAKE" -query QT_INSTALL_PLUGINS)"
WLPLUG=(wayland-shell-integration/libxdg-shell.so wayland-graphics-integration-client/libqt-plugin-wayland-egl.so
        wayland-decoration-client/libbradient.so)
for p in "${WLPLUG[@]}"; do install -Dm755 "$QTPLUG/$p" "$APPDIR/usr/plugins/$p"; done

# Pass 1: collect libraries + Qt plugins (no packaging yet); the Wayland plugins' libraries too.
"$T/appimage/linuxdeploy-x86_64.AppImage" --appdir "$APPDIR" --plugin qt \
  -d "$DESKTOP" -i "$APPDIR/usr/share/icons/hicolor/scalable/apps/veyamux.svg" \
  $(for p in "${WLPLUG[@]}"; do printf -- '--deploy-deps-only %s ' "$APPDIR/usr/plugins/$p"; done)
for p in "${WLPLUG[@]}"; do test -f "$APPDIR/usr/plugins/$p" || { echo "missing Qt Wayland plugin $p" >&2; exit 1; }; done
test -f "$APPDIR"/usr/lib/libQt6WaylandEglClientHwIntegration.so.6 || { echo "missing libQt6WaylandEglClientHwIntegration" >&2; exit 1; }

# The Vulkan loader and every GPU driver must come from the HOST (RADV/ANV/NVIDIA ICDs live there).
find "$APPDIR" \( -name 'libvulkan.so*' -o -name 'libGL.so*' -o -name 'libEGL.so*' -o -name 'libGLX*.so*' -o -name 'libOpenGL.so*' \
  -o -name 'libdrm*.so*' -o -name 'libgbm.so*' -o -name 'libwayland-*.so*' -o -name 'libsystemd.so*' -o -name 'libdbus-1.so*' \
  -o -name 'libva.so*' -o -name 'libva-*.so*' \) -delete
# libva too (instant replay / recording use VA-API): the host's libva knows where the host's VA driver lives
# (/usr/lib64/dri on Fedora/Bazzite, /usr/lib/x86_64-linux-gnu/dri on Debian/Ubuntu); a bundled one would not find it.

# NOTE: AppRun is a plain symlink to the binary, so env setup lives in main.cpp (not in apprun-hooks).

# Pass 2: build the AppImage from the cleaned AppDir (appimagetool does not re-resolve libraries).
mkdir -p "$OUT"
# Update information: AppImageUpdate / Gear Lever find new versions among the GitHub releases (upload the .zsync file
# next to the AppImage in every release).
UPDATE_INFO="${VEYAMUX_UPDATE_INFO:-$DEFAULT_UPDATE}"
( cd "$OUT" && ARCH=x86_64 "$T/appimage/appimagetool-x86_64.AppImage" --no-appstream --runtime-file "$T/appimage/runtime-x86_64" -u "$UPDATE_INFO" "$APPDIR" "$NAME" )
echo "Built: $OUT/$NAME (+ .zsync for the release)"
