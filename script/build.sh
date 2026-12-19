#!/usr/bin/env bash
# -*- coding: utf-8 -*-
# Copyright (C) 2026 HQZ-OhNone <ohnone_hqz@outlook.com>
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by the
# Free Software Foundation, either version 3 of the License, or (at your
# option) any later version.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
# General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program. If not, see <https://www.gnu.org/licenses/>.

# Linux build: compile every UI, package TOML data, and exclude unused Qt modules.

set -euo pipefail

# 无论从哪个目录调用，都切换到仓库根目录。
cd "$(dirname "$0")/.."

echo "安裝 Nuitka 與 PySide6"
python -m pip install --upgrade pip
pip install nuitka==4.1.3 PySide6==6.11.1

echo "編譯全部 .ui 為 Python 模塊到 lib/ ..."
mkdir -p lib
for ui_file in ui/*.ui; do
  ui_name=$(basename "$ui_file" .ui | tr '[:upper:]' '[:lower:]')
  pyside6-uic "$ui_file" -o "lib/ui_${ui_name}.py"
done

echo "用 Nuitka 編譯項目"
nuitka \
  --standalone \
  --enable-plugin=pyside6 \
  --include-data-file=ui/randname1.png=ui/randname1.png \
  --include-data-file=ui/randname-start.png=ui/randname-start.png \
  --include-data-file=.config.default.toml=.config.default.toml \
  --include-data-file=.name.default.toml=.name.default.toml \
  --include-data-dir=config=config \
  --include-data-dir=doc=doc \
  --output-dir=build \
  --output-filename=randname \
  --show-progress \
  --lto=yes \
  --assume-yes-for-downloads \
  --nofollow-import-to=PySide6.QtDesigner \
  --nofollow-import-to=PySide6.QtUiTools \
  --nofollow-import-to=PySide6.QtSql \
  --nofollow-import-to=PySide6.QtTest \
  --nofollow-import-to=PySide6.QtXml \
  main.py

echo "構建完成，Nuitka 輸出目錄：build/"

# ─────────────────────────────────────────────────────────────
# 定位 Nuitka 輸出目錄，並編譯實驗性獨立 splash 啟動器。
# 啟動器僅隨包分發，默認入口仍是 randname；編譯失敗不中斷構建。
# ─────────────────────────────────────────────────────────────
if [ -d build/main.dist ]; then
  DIST_DIR=build/main.dist
elif [ -d build/randname.dist ]; then
  DIST_DIR=build/randname.dist
else
  echo "ERROR: 找不到 Nuitka 輸出目錄（build/main.dist 或 build/randname.dist）" >&2
  exit 1
fi

if command -v gcc >/dev/null 2>&1 && pkg-config --exists x11 libpng; then
  LAUNCHER_EXTRA=()
  # 偵測到 wayland-scanner 與 wayland-client 時啟用原生 Wayland（失敗回退 X11）。
  if command -v wayland-scanner >/dev/null 2>&1 && pkg-config --exists wayland-client; then
    mkdir -p build/wayland
    wayland-scanner private-code script/wayland/xdg-shell.xml build/wayland/xdg-shell.c
    wayland-scanner client-header script/wayland/xdg-shell.xml build/wayland/xdg-shell.h
    LAUNCHER_EXTRA=(-DHAVE_WAYLAND -Ibuild/wayland build/wayland/xdg-shell.c $(pkg-config --cflags --libs wayland-client))
    echo "啟動器 Wayland 支援已啟用"
  else
    echo "未偵測到 wayland-scanner/wayland-client，啟動器僅支援 X11。"
  fi
  if gcc -O2 -o "$DIST_DIR/randname-launcher" script/launcher_linux.c "${LAUNCHER_EXTRA[@]}" $(pkg-config --cflags --libs x11 libpng); then
    echo "啟動器已編譯：$DIST_DIR/randname-launcher"
  else
    echo "WARN: 啟動器編譯失敗，跳過（不影響主程序打包）。" >&2
  fi
else
  echo "未偵測到 gcc 或 x11/libpng 開發頭文件，跳過啟動器編譯。"
fi

# ─────────────────────────────────────────────────────────────
# Linux AppImage：把 Nuitka standalone 目錄包成單一 AppImage。
# 設定 SKIP_APPIMAGE=1 可只保留 build/ 下的 standalone 目錄。
# ─────────────────────────────────────────────────────────────
if [ "${SKIP_APPIMAGE:-0}" = "1" ]; then
  echo "已設定 SKIP_APPIMAGE=1，跳過 AppImage 打包。"
  exit 0
fi

VERSION=$(sed -n 's/^APP_VERSION = "\([^"]*\)"/\1/p' lib/version.py | head -n 1)
if [ -z "$VERSION" ]; then
  echo "ERROR: 無法從 lib/version.py 讀取 APP_VERSION" >&2
  exit 1
fi

APPDIR=build/AppDir
APPIMAGE_OUT="build/randname-${VERSION}.linux.x86_64.AppImage"
rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" \
         "$APPDIR/usr/share/applications" \
         "$APPDIR/usr/share/icons/hicolor/256x256/apps"
cp -a "$DIST_DIR/." "$APPDIR/usr/bin/"
cp ui/randname1.png "$APPDIR/usr/share/icons/hicolor/256x256/apps/randname.png"
cp ui/randname1.png "$APPDIR/randname.png"

cat > "$APPDIR/randname.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=randname
Comment=Classroom random name picker
Exec=randname
Icon=randname
Categories=Education;
Terminal=false
X-AppImage-Version=${VERSION}
EOF
cp "$APPDIR/randname.desktop" "$APPDIR/usr/share/applications/randname.desktop"

cat > "$APPDIR/AppRun" <<'EOF'
#!/bin/sh
HERE=$(dirname "$(readlink -f "$0")")
exec "$HERE/usr/bin/randname" "$@"
EOF
chmod +x "$APPDIR/AppRun" "$APPDIR/usr/bin/randname"

APPIMAGETOOL_BIN="${APPIMAGETOOL:-}"
if [ -z "$APPIMAGETOOL_BIN" ]; then
  mkdir -p build/appimage-tools
  APPIMAGETOOL_BIN="build/appimage-tools/appimagetool-x86_64.AppImage"
  if [ ! -x "$APPIMAGETOOL_BIN" ]; then
    echo "下載 appimagetool..."
    curl -fL --retry 3 --connect-timeout 20 \
      -o "$APPIMAGETOOL_BIN" \
      "https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage"
    chmod +x "$APPIMAGETOOL_BIN"
  fi
fi

APPIMAGE_RUNTIME_BIN="${APPIMAGE_RUNTIME:-}"
if [ -z "$APPIMAGE_RUNTIME_BIN" ]; then
  mkdir -p build/appimage-tools
  APPIMAGE_RUNTIME_BIN="build/appimage-tools/runtime-x86_64"
  if [ ! -x "$APPIMAGE_RUNTIME_BIN" ]; then
    echo "下載 AppImage type2 runtime..."
    curl -fL --retry 3 --connect-timeout 20 \
      -o "$APPIMAGE_RUNTIME_BIN" \
      "https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64"
    chmod +x "$APPIMAGE_RUNTIME_BIN"
  fi
fi

echo "打包 AppImage：${APPIMAGE_OUT}"
rm -f "$APPIMAGE_OUT"
# --appimage-extract-and-run 不依賴系統 FUSE，CI 與容器內也能執行。
ARCH=x86_64 VERSION="$VERSION" "$APPIMAGETOOL_BIN" \
  --appimage-extract-and-run \
  --no-appstream \
  --runtime-file "$APPIMAGE_RUNTIME_BIN" \
  "$APPDIR" "$APPIMAGE_OUT"
chmod +x "$APPIMAGE_OUT"
echo "AppImage 完成：${APPIMAGE_OUT}"
