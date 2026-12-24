#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

zig="${ZIG:-zig}"
winrt="${CPPWINRT:?Set CPPWINRT to the folder that contains the winrt headers}"
mkdir -p build dist

for arch in ${ARCHS:-x86_64 aarch64}; do
	label=$([ "$arch" = x86_64 ] && echo x64 || echo arm64)
	out="build/$label"
	mkdir -p "$out"
	flags=(-target "$arch-windows-gnu" -std=c++20 -O2 -DUNICODE -D_UNICODE -DNDEBUG -DWINRT_LEAN_AND_MEAN -Wno-deprecated-declarations -Wno-ignored-attributes)

	for unit in Tap Shell Motion Panel; do
		[ -f "src/shell/$unit.cpp" ] || continue
		if [ ! -f "$out/$unit.o" ] || [ -n "$(find src/shell src/common -newer "$out/$unit.o" -name "*.h")" ] || [ "src/shell/$unit.cpp" -nt "$out/$unit.o" ]; then
			"$zig" c++ "${flags[@]}" -isystem "$winrt" -c "src/shell/$unit.cpp" -o "$out/$unit.o" &
		fi
	done
	for job in $(jobs -p); do wait "$job"; done

	"$zig" c++ "${flags[@]}" -shared -s "$out"/{Tap,Shell,Motion}.o $([ -f "$out/Panel.o" ] && echo "$out/Panel.o") -o "$out/umbra-shell.dll" \
		-lole32 -loleaut32 -luser32 -lgdi32 -ladvapi32 -lapi-ms-win-core-winrt-l1-1-0 -lapi-ms-win-core-winrt-string-l1-1-0 -lapi-ms-win-core-winrt-error-l1-1-1

	cp src/host/{Umbra.rc,Umbra.ico,Umbra.manifest} "$out/"
	(cd "$out" && "$zig" rc /:auto-includes gnu Umbra.rc Umbra.res)
	"$zig" c++ "${flags[@]}" -s -municode -Wl,--subsystem,windows src/host/main.cpp "$out/Umbra.res" -o "dist/Umbra-$label.exe" \
		-lole32 -luuid -luser32 -lgdi32 -lshell32 -lshlwapi -ladvapi32 -lcomctl32 -lpsapi
	rm -f dist/*.pdb
	python3 - "dist/Umbra-$label.exe" <<'CHECK'
import struct, sys
data = open(sys.argv[1], "rb").read()
header = struct.unpack_from("<I", data, 60)[0]
if struct.unpack_from("<H", data, header + 24 + 68)[0] != 2:
	sys.exit("Umbra.exe must use the Windows subsystem")
CHECK
done
ls -la dist
