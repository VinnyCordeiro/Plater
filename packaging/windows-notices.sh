#!/usr/bin/env bash
# Writes THIRD_PARTY_NOTICES.txt and licenses/ for the DLLs in the folder $1.
# Run from the repository root, inside an MSYS2 UCRT64 shell.
set -euo pipefail
export LC_ALL=C
dist=$1
prefix=${PREFIX:-/ucrt64}
db=${PACMAN_DB:-/var/lib/pacman/local}

mkdir -p "$dist/licenses"
cp packaging/licenses/*.txt "$dist/licenses/"

# Find the MSYS2 package that each bundled DLL (libraries and Qt plugins) came from
packages=""
unknown=""
while IFS= read -r dll; do
    name=$(basename "$dll")
    source=$(find "$prefix/bin" "$prefix/share/qt5/plugins" -name "$name" -print -quit)
    if [ -n "$source" ] && package=$(pacman -Qoq "$source" 2>/dev/null); then
        packages+="$package"$'\n'
    else
        unknown+="$name"$'\n'
    fi
done < <(find "$dist" -iname '*.dll' | sort)

field() { pacman -Qi "$1" | sed -n "s/^$2 *: //p"; }

out="$dist/THIRD_PARTY_NOTICES.txt"
cat > "$out" <<'TEXT'
THIRD-PARTY NOTICES

Plater is distributed under CC BY-NC 3.0 (see LICENSE).

This package also includes the libraries listed below, unmodified. Qt is used
under the LGPLv3. The license texts are in the licenses folder.
TEXT

for package in $(printf '%s' "$packages" | sort -u); do
    short=${package#mingw-w64-ucrt-x86_64-}
    version=$(field "$package" Version)
    base=$(sed -n '/^%BASE%$/{n;p;}' "$db/$package-$version/desc")
    {
        echo
        echo "$short $version"
        echo "  License: $(field "$package" Licenses | sed 's/spdx://g')"
        echo "  Project: $(field "$package" URL)"
        echo "  Source:  https://repo.msys2.org/mingw/sources/${base:-$package}-$version.src.tar.zst"
    } >> "$out"
    found=0
    while IFS= read -r file; do
        if [ -f "$file" ]; then
            mkdir -p "$dist/licenses/$short"
            cp "$file" "$dist/licenses/$short/"
            found=1
        fi
    done < <(pacman -Qlq "$package" | grep '/share/licenses/' || true)
    if [ "$found" = 0 ]; then
        echo "::warning::No license file shipped by $package"
    fi
done

if [ -n "$unknown" ]; then
    printf '\nFiles of unidentified origin:\n%s' "$unknown" >> "$out"
    echo "::warning::DLLs with no known package: $(echo $unknown)"
fi
