#!/usr/bin/env bash
# Called by the appimage target from the repository root on Arch x86_64.
set -euo pipefail
export LC_ALL=C.UTF-8
binary=$1 vnc=$2 version=$3 qmake=$4
tools="$PWD/.deps/appimage"
tool="$tools/appimagetool-x86_64.AppImage"
runtime="$tools/runtime-x86_64"
echo "e8c1169c4af66c3184d7ee110713d4be04befe671fa358e2c1591ee840553b03  $tool" | sha256sum -c -
echo "617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46  $runtime" | sha256sum -c -

mkdir -p build
stage=$(mktemp -d "$PWD/build/appimage.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
app="$stage/PiLink.AppDir"
usr="$app/usr"
mkdir -p "$usr"/{bin,lib,plugins,qml,share/licenses}
install -m755 "$binary" "$usr/bin/pilink"
install -m755 packaging/appimage/AppRun "$app/AppRun"
install -Dm644 packaging/appimage/pilink.desktop "$usr/share/applications/pilink.desktop"
install -Dm644 resources/icons/logo.svg "$usr/share/icons/hicolor/scalable/apps/pilink.svg"
mkdir -p "$usr/share/icons/hicolor/256x256/apps"
rsvg-convert -w 256 -h 256 resources/icons/logo.svg -o "$usr/share/icons/hicolor/256x256/apps/pilink.png"
ln -s usr/share/applications/pilink.desktop "$app/pilink.desktop"
ln -s usr/share/icons/hicolor/256x256/apps/pilink.png "$app/pilink.png"
ln -s pilink.png "$app/.DirIcon"
install -Dm644 LICENSE "$usr/share/licenses/PiLink/LICENSE"
printf '[Paths]\nPrefix=..\nPlugins=plugins\nQmlImports=qml\n' > "$usr/bin/qt.conf"

qml=$("$qmake" -query QT_INSTALL_QML)
plugins=$("$qmake" -query QT_INSTALL_PLUGINS)
shopt -s nullglob
for module in QML QtCore QtQml QtQml/{Models,WorkerScript} QtQuick \
    QtQuick/{Layouts,Templates,Window,Shapes,Effects,Controls,Controls/impl,Controls/Basic,Controls/Basic/impl}; do
    mkdir -p "$usr/qml/$module"
    cp -L "$qml/$module"/{qmldir,*.so,*.qml} "$usr/qml/$module/"
done
for plugin in platforms/libq{wayland,xcb,offscreen}.so imageformats/libqsvg.so \
    iconengines/libqsvgicon.so platforminputcontexts/libcomposeplatforminputcontextplugin.so \
    wayland-shell-integration/libxdg-shell.so \
    wayland-graphics-integration-client/libqt-plugin-wayland-egl.so \
    wayland-decoration-client/libbradient.so xcbglintegrations/libqxcb-{egl,glx}-integration.so; do
    install -Dm755 "$plugins/$plugin" "$usr/plugins/$plugin"
done

# Include the transitive dependencies of dynamic QML and platform plugins too.
# The host supplies glibc, the graphics driver stack and its device manager.
mapfile -d '' objects < <(find "$usr/plugins" "$usr/qml" -name '*.so' -print0)
LD_LIBRARY_PATH="$(dirname "$vnc")" ldd "$usr/bin/pilink" "${objects[@]}" > "$stage/links"
if grep 'not found' "$stage/links"; then exit 1; fi
awk '$1 ~ /^lib/ && $2=="=>" && $3 ~ /^\// {print $1, $3}' "$stage/links" | sort -u > "$stage/libs"
while read -r soname path; do
    case "$soname" in
        libc.so.*|libm.so.*|libdl.so.*|libpthread.so.*|librt.so.*|libresolv.so.*|libudev.so.*|\
        libGL.so.*|libGLX.so.*|libGLdispatch.so.*|libOpenGL.so.*|libEGL.so.*|libdrm.so.*) continue ;;
    esac
    cp -L "$path" "$usr/lib/$soname"
    printf '%s\n' "$soname" >> "$usr/share/licenses/PiLink/libraries.txt"
done < "$stage/libs"
cp -rL /usr/share/licenses/qt6-base "$usr/share/licenses/"
if [[ -r /var/lib/pacman/local ]]; then
    awk '$2 ~ /^\/usr\/lib\// {print $2}' "$stage/libs" | xargs pacman -Qqo | sort -u > "$stage/packages"
    while read -r pkg; do
        if [[ -d /usr/share/licenses/$pkg && ! -L /usr/share/licenses/$pkg ]]; then
            cp -rL "/usr/share/licenses/$pkg" "$usr/share/licenses/"
        fi
    done < "$stage/packages"
fi

name="PiLink-$version-x86_64.AppImage"
ARCH=x86_64 "$tool" --appimage-extract-and-run --no-appstream \
    --runtime-file "$runtime" "$app" "$stage/$name"
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software QT_FORCE_STDERR_LOGGING=1 \
    "$stage/$name" --appimage-extract-and-run --smoke-test
mv "$stage/$name" "build/$name"
(cd build && sha256sum "$name" > "$name.sha256")
echo "AppImage: $PWD/build/$name"
