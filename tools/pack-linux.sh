#!/bin/bash
# tools/pack-linux.sh <build folder> <prefix with Qt> <output folder>
# Makes a folder that starts on any recent desktop Linux without installing anything.
set -e
build=$(readlink -f "$1") qt=$(readlink -f "$2") out=$(readlink -m "$3")/WorkspaceManager
here=$(dirname "$(readlink -f "$0")")/..
rm -rf "$out"
mkdir -p "$out"/{bin,lib/fallback,lib/qt6/plugins,lib/qt6/qml/QtQuick/Controls,share/uwm,share/icons}

cp "$build/src/uwm" "$out/bin/"
cp -r "$here/scripts" "$out/share/uwm/" && rm -rf "$out/share/uwm/scripts/__pycache__"
cp "$here/assets/images/icon.png" "$out/share/icons/uwm.png"
# the languages for reading text off the screen go inside (Apache-2.0, tesseract-ocr/tessdata_fast)
tess=${TESSDATA:-/usr/share/tesseract-ocr/5/tessdata}
mkdir -p "$out/share/uwm/tessdata"
cp "$tess"/{eng,rus,ukr}.traineddata "$out/share/uwm/tessdata/"
printf '[Paths]\nPrefix=..\nPlugins=lib/qt6/plugins\nQmlImports=lib/qt6/qml\n' > "$out/bin/qt.conf"

plugins=$qt/lib/qt6/plugins
for p in platforms/libqxcb.so platforms/libqwayland.so iconengines imageformats/libq{gif,ico,jpeg,svg,webp}.so \
         platforminputcontexts platformthemes/libqxdgdesktopportal.so tls/libqopensslbackend.so xcbglintegrations \
         wayland-decoration-client wayland-graphics-integration-client wayland-shell-integration; do
    mkdir -p "$out/lib/qt6/plugins/$(dirname $p)"
    cp -r "$plugins/$p" "$out/lib/qt6/plugins/$(dirname $p)/"
done
qml=$qt/lib/qt6/qml
cp -r "$qml/QtCore" "$qml/QtQml" "$out/lib/qt6/qml/"
cp "$qml"/QtQuick/{qmldir,*.so,*.qmltypes} "$out/lib/qt6/qml/QtQuick/"
cp -r "$qml"/QtQuick/{Dialogs,Layouts,Templates,Window,Shapes,Effects} "$out/lib/qt6/qml/QtQuick/" 2>/dev/null || true
cp "$qml"/QtQuick/Controls/{qmldir,*.so} "$out/lib/qt6/qml/QtQuick/Controls/"
cp -r "$qml"/QtQuick/Controls/{Basic,impl} "$out/lib/qt6/qml/QtQuick/Controls/"
[ -d "$qml/Qt/labs/folderlistmodel" ] && mkdir -p "$out/lib/qt6/qml/Qt/labs" && cp -r "$qml/Qt/labs/folderlistmodel" "$out/lib/qt6/qml/Qt/labs/"

# What belongs to the system: glibc, the video driver, OpenSSL with its certificates.
system='^(ld-linux.*|lib(c|m|dl|util|pthread|rt|resolv)\.so.*|lib(GL|EGL|GLX|GLdispatch|OpenGL|GLESv2|drm|gbm|vulkan)\.so.*|lib(ssl|crypto)\.so.*)$'
# Better from the system, the copy is used only when there is none.
spare='^(lib(stdc\+\+|gcc_s|pulse|pulsecommon.*|sndfile|asyncns|FLAC|ogg|opus|vorbis|vorbisenc|mpg123|mp3lame|systemd|cap)[.-].*)$'
mapfile -t files < <(find "$out" -type f \( -name '*.so*' -o -name uwm \))
LD_LIBRARY_PATH=$qt/lib ldd "${files[@]}" 2>/dev/null | sed -n 's/.* => \(\/[^ ]*\).*/\1/p' | sort -u | while read -r lib; do
    name=$(basename "$lib")
    [[ $name =~ $system ]] && continue
    case $(readlink -f "$lib") in "$qt"/*) ;; *) continue ;; esac
    if [[ $name =~ $spare ]]; then cp -L "$lib" "$out/lib/fallback/$name"; else cp -L "$lib" "$out/lib/$name"; fi
done
cp -L "$qt"/lib/pulseaudio/libpulsecommon-*.so "$out/lib/fallback/" 2>/dev/null || true

chmod -R u+w "$out"
find "$out" -type f \( -name '*.so*' -o -name uwm \) | while read -r f; do
    strip --strip-unneeded "$f" 2>/dev/null || true
    patchelf --set-rpath "\$ORIGIN/$(realpath --relative-to="$(dirname "$f")" "$out/lib")" "$f"
done

cat > "$out/start.sh" <<'S'
#!/bin/sh
# Starts Workspace Manager from this folder, nothing gets installed.
#   ./start.sh                 the window
#   ./start.sh --menu          adds it to the menu of programs (again to refresh)
#   ./start.sh --page audio    any command from Settings
here=$(dirname "$(readlink -f "$0")")
export UWM_LAUNCHER="$here/start.sh"
if [ "$1" = "--menu" ]; then
    menu=${XDG_DATA_HOME:-$HOME/.local/share}/applications
    mkdir -p "$menu"
    printf '[Desktop Entry]\nType=Application\nName=Workspace Manager\nComment=Ultimate Workspace Manager\nExec="%s"\nIcon=%s\nCategories=Utility;Development;\nStartupWMClass=uwm\n' \
        "$here/start.sh" "$here/share/icons/uwm.png" > "$menu/uwm.desktop"
    echo "$menu/uwm.desktop"
    exit 0
fi
# An old system may lack the C++ library or PulseAudio the program was built with.
if ldd "$here/bin/uwm" "$here/lib/libQt6Core.so.6" 2>&1 | grep -q "not found"; then
    export UWM_LD_BEFORE="$LD_LIBRARY_PATH"
    export LD_LIBRARY_PATH="$here/lib/fallback${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi
[ -f /etc/fonts/fonts.conf ] && export FONTCONFIG_PATH=/etc/fonts FONTCONFIG_FILE=/etc/fonts/fonts.conf
[ -d /usr/share/X11/xkb ] && export XKB_CONFIG_ROOT=/usr/share/X11/xkb
[ -d /usr/share/X11/locale ] && export XLOCALEDIR=/usr/share/X11/locale
unset QT_PLUGIN_PATH QML2_IMPORT_PATH QML_IMPORT_PATH QT_STYLE_OVERRIDE
exec "$here/bin/uwm" "$@"
S
chmod +x "$out/start.sh"
du -sh "$out"
