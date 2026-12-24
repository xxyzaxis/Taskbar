#!/usr/bin/env bash
set -euo pipefail
source="$1" target="$2" version="$3"
rm -rf "$target"
mkdir -p "$target/$version"
cp "$source"/Setup-{x64,arm64}.exe "$target/$version/"
{
	echo "version=$version"
	for arch in x64 arm64; do
		file="$target/$version/Setup-$arch.exe"
		echo "$arch.size=$(stat -c %s "$file")"
		echo "$arch.sha256=$(sha256sum "$file" | cut -d' ' -f1)"
	done
} > "$target/manifest.ini"
cat "$target/manifest.ini"
