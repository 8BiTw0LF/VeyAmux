#!/bin/sh
# Starts VeyAmux in each theme (software OpenGL, a virtual screen) and saves the start screen: fails when the interface does
# not load, a shader does not compile, or no picture comes. Use: tests/run_start_test.sh <build dir>
set -eu
bin=$(cd "$1" && pwd)/veyamux; tmp=$(mktemp -d); bad=0
for th in vice code inferno retro; do
    h=$tmp/$th; mkdir -p "$h/.config/VeyAmux"; printf '[ui]\nlang=en\ntheme=%s\n' $th | tee "$h/.config/VeyAmux/VeyAmux.conf" > "$h/.config/VeyAmux/VeyAmux-Debug.conf"
    env HOME="$h" XDG_CONFIG_HOME="$h/.config" XDG_DATA_HOME="$h/.local/share" QT_QPA_PLATFORM=xcb QSG_RHI_BACKEND=opengl VEYAMUX_NO_GPU=1 \
        LIBGL_ALWAYS_SOFTWARE=1 VEYAMUX_LSFG_AUTOINSTALL=0 VEYAMUX_GRAB_SIZE=1280x720 VEYAMUX_GRAB_AT=6000 \
        timeout 90 xvfb-run -a -s "-screen 0 1280x800x24 +extension GLX" "$bin" --grab "$h/start.png" > "$h/log" 2>&1 || true
    if grep -qE "failed to load component|Failed to (compile|deserialize|build)|qrc:/qml/.*(Error|Expected|is not defined)|ShaderEffect.*(rror|ailed)" "$h/log" || [ ! -s "$h/start.png" ]; then
        echo "start screen $th: FAILED"; grep -vE "^ *$" "$h/log" | tail -15; bad=1
    else echo "start screen $th: ok ($(stat -c %s "$h/start.png") bytes)"; fi
done
exit $bad
