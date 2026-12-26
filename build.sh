#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

zig="${ZIG:-zig}"
winrt="${CPPWINRT:?Set CPPWINRT to the folder that contains the winrt headers}"
version="${VERSION:-$(cat VERSION)}"
secure=1 host=raw.githubusercontent.com port=443 path=/xxyzaxis/Taskbar/updates/
if [ -n "${TEST_VERSION:-}" ]; then
	version="$TEST_VERSION"
	[ -z "${TEST_PORT:-}" ] || { secure=0; host=127.0.0.1; port="$TEST_PORT"; path=/; }
fi
target="${OUT:-dist}"
work="${WORK:-build}"
mkdir -p "$work" "$target"

for arch in ${ARCHS:-x86_64 aarch64}; do
	label=$([ "$arch" = x86_64 ] && echo x64 || echo arm64)
	out="$work/$label"
	mkdir -p "$out"
	flags=(-target "$arch-windows-gnu" -std=c++20 -O2 -DUNICODE -D_UNICODE -DNDEBUG -DWINRT_LEAN_AND_MEAN -Wno-deprecated-declarations -Wno-ignored-attributes ${FLAGS:-})

	for unit in Tap Shell Motion Panel Media Arrange; do
		[ -f "src/shell/$unit.cpp" ] || continue
		if [ ! -f "$out/$unit.o" ] || [ -n "$(find src/shell src/common -newer "$out/$unit.o" -name "*.h")" ] || [ "src/shell/$unit.cpp" -nt "$out/$unit.o" ]; then
			"$zig" c++ "${flags[@]}" -isystem "$winrt" -c "src/shell/$unit.cpp" -o "$out/$unit.o" &
		fi
	done
	for job in $(jobs -p); do wait "$job"; done

	"$zig" c++ "${flags[@]}" -shared -s "$out"/{Tap,Shell,Motion,Media,Arrange}.o $([ -f "$out/Panel.o" ] && echo "$out/Panel.o") -o "$out/style.dll" \
		-lole32 -loleaut32 -luser32 -lgdi32 -ladvapi32 -lapi-ms-win-core-winrt-l1-1-0 -lapi-ms-win-core-winrt-string-l1-1-0 -lapi-ms-win-core-winrt-error-l1-1-1 -lapi-ms-win-core-winrt-error-l1-1-0

	cat > "$out/Version.h" <<HEADER
#pragma once
#define APP_VERSION L"$version"
#define APP_TEXT "$version"
#define APP_NUMBERS ${version//./,},0
#define UPDATE_HOST L"$host"
#define UPDATE_PORT $port
#define UPDATE_PATH L"$path"
#define UPDATE_SECURE $secure
HEADER
	cp src/host/{App.rc,App.ico,App.manifest} "$out/"
	(cd "$out" && "$zig" rc /:auto-includes gnu App.rc App.res)
	"$zig" c++ "${flags[@]}" -s -municode -Wl,--subsystem,windows -I "$out" src/host/main.cpp src/host/Desktop.cpp src/host/Groups.cpp "$out/App.res" -o "$target/Setup-$label.exe" \
		-lole32 -luuid -luser32 -lgdi32 -lshell32 -lshlwapi -ladvapi32 -lcomctl32 -lpsapi
	rm -f "$target"/*.pdb
	python3 - "$target/Setup-$label.exe" <<'CHECK'
import struct, sys
data = open(sys.argv[1], "rb").read()
header = struct.unpack_from("<I", data, 60)[0]
if struct.unpack_from("<H", data, header + 24 + 68)[0] != 2:
	sys.exit("The app must use the Windows subsystem")
CHECK
done
ls -la "$target"
