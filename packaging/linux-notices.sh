#!/usr/bin/env bash
# Writes THIRD_PARTY_NOTICES.txt and licenses/ into the AppImage folder $1,
# for the libraries that linuxdeploy copied there from Ubuntu or Debian.
# Run from the repository root.
set -euo pipefail
export LC_ALL=C
appdir=$1
dest="$appdir/usr/bin"

mkdir -p "$dest/licenses/common"
cp LICENSE "$dest/"
cp packaging/licenses/*.txt "$dest/licenses/"
# The Debian copyright files refer to these texts
cp -L /usr/share/common-licenses/* "$dest/licenses/common/"

packages=""
unknown=""
while IFS= read -r lib; do
    name=$(basename "$lib")
    package=$(dpkg-query -S "*/$name" 2>/dev/null | head -n 1 | cut -d: -f1 || true)
    if [ -n "$package" ]; then
        packages+="$package"$'\n'
    else
        unknown+="$name"$'\n'
    fi
done < <(find "$appdir/usr/lib" "$appdir/usr/plugins" -name '*.so*' | sort)

field() { dpkg-query -W -f="\${$2}" "$1" 2>/dev/null | head -n 1; }

out="$dest/THIRD_PARTY_NOTICES.txt"
cat > "$out" <<'TEXT'
THIRD-PARTY NOTICES

Plater is distributed under CC BY-NC 3.0 (see LICENSE).

This package also includes the libraries listed below. Packaging only strips
them and adjusts their search paths. Qt is used under the LGPLv3. The license
texts are in the licenses folder.

The AppImage starts through the AppImage type 2 runtime:
https://github.com/AppImage/type2-runtime
TEXT

for package in $(printf '%s' "$packages" | sort -u); do
    {
        echo
        echo "$package $(field "$package" Version)"
        echo "  License: see licenses/$package/copyright"
        echo "  Project: $(field "$package" Homepage)"
        echo "  Source:  https://launchpad.net/ubuntu/+source/$(field "$package" source:Package)/$(field "$package" source:Version)"
    } >> "$out"
    if [ -f "/usr/share/doc/$package/copyright" ]; then
        mkdir -p "$dest/licenses/$package"
        cp -L "/usr/share/doc/$package/copyright" "$dest/licenses/$package/"
    else
        echo "::warning::No copyright file for $package"
    fi
done

if [ -n "$unknown" ]; then
    printf '\nFiles of unidentified origin:\n%s' "$unknown" >> "$out"
    echo "::warning::Libraries with no known package: $(echo $unknown)"
fi
