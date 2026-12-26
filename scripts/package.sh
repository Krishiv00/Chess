set -eu

version=$1
platform=$2
sfml=$3

APPIMAGETOOL_VERSION=1.9.0

rm -rf out stage
mkdir -p out stage/Chess++UCI

test -d dist/GUI/Resources || { echo "Resources/ is missing, is it committed?" >&2; exit 1; }

gui_name="chess-gui-$version-$platform"
uci_name="chess-uci-$version-$platform"
cp dist/UCI/Chess++UCI stage/Chess++UCI/

package_macos() {
    app="stage/Chess++GUI.app/Contents"
    mkdir -p "$app/MacOS" "$app/Frameworks" "$app/Resources" stage/icon.iconset

    cp dist/GUI/Chess++GUI "$app/MacOS/Chess++GUI-bin"
    cp -P "$sfml"/libsfml-* "$app/Frameworks/"
    cp -R dist/GUI/Resources/. "$app/Resources/"
    cc -O2 -Wall -o "$app/MacOS/Chess++GUI" scripts/macos-launcher.c

    for size in 16 32 128 256 512; do
        double=$((size * 2))
        sips -z $size $size Resources/icon.png --out "stage/icon.iconset/icon_${size}x${size}.png" >/dev/null
        sips -z $double $double Resources/icon.png --out "stage/icon.iconset/icon_${size}x${size}@2x.png" >/dev/null
    done
    iconutil -c icns stage/icon.iconset -o "$app/Resources/AppIcon.icns"

    cat > "$app/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>Chess++</string>
    <key>CFBundleIdentifier</key><string>io.github.chesspp.gui</string>
    <key>CFBundleExecutable</key><string>Chess++GUI</string>
    <key>CFBundleIconFile</key><string>AppIcon</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>${version#v}</string>
    <key>CFBundleVersion</key><string>${version#v}</string>
    <key>LSMinimumSystemVersion</key><string>${MACOSX_DEPLOYMENT_TARGET:-13.3}</string>
</dict>
</plist>
PLIST

    # Ad-hoc signature: not notarized, but the bundle is intact and runs on Apple Silicon
    codesign --force --deep --sign - stage/Chess++GUI.app
    codesign --verify --deep --strict stage/Chess++GUI.app

    ditto -c -k --norsrc --keepParent stage/Chess++GUI.app "out/$gui_name.zip"
    ditto -c -k --norsrc --keepParent stage/Chess++UCI "out/$uci_name.zip"
}

package_linux() {
    dir=stage/AppDir
    mkdir -p "$dir/lib"

    cp -R dist/GUI/. "$dir/"
    cp -P "$sfml"/libsfml-* "$dir/lib/"
    cp Resources/icon.png "$dir/chesspp.png"

    # The AppImage is read-only, so run from a writable folder that links to the assets
    cat > "$dir/AppRun" <<'APPRUN'
#!/bin/sh
here=$(dirname "$(readlink -f "$0")")
data="${XDG_DATA_HOME:-$HOME/.local/share}/Chess++"
mkdir -p "$data" && ln -sfn "$here/Resources" "$data/Resources" && cd "$data" || exit 1
exec "$here/Chess++GUI" "$@"
APPRUN
    chmod +x "$dir/AppRun"

    cat > "$dir/chesspp.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Chess++
Exec=Chess++GUI
Icon=chesspp
Categories=Game;BoardGame;
DESKTOP

    case $platform in
        linux-x86_64) arch=x86_64 ;;
        linux-arm64) arch=aarch64 ;;
        *) echo "Unknown platform: $platform" >&2; exit 1 ;;
    esac
    curl -fsSL --retry 3 -o stage/appimagetool \
        "https://github.com/AppImage/appimagetool/releases/download/$APPIMAGETOOL_VERSION/appimagetool-$arch.AppImage"
    chmod +x stage/appimagetool
    ARCH=$arch stage/appimagetool --appimage-extract-and-run "$dir" "out/$gui_name.AppImage"

    tar -czf "out/$uci_name.tar.gz" -C stage Chess++UCI
}

case $platform in
    macos-*) package_macos ;;
    linux-*) package_linux ;;
    *) echo "Unknown platform: $platform" >&2; exit 1 ;;
esac
rm -rf stage
