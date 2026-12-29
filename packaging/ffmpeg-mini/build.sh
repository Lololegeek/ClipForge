# Builds the trimmed FFmpeg and fills .deps/ffmpeg-mini/bin. Run in an MSYS2 UCRT64 shell.
set -e
[ "$MSYSTEM" = UCRT64 ] || { echo "Run this script in an MSYS2 UCRT64 shell." >&2; exit 1; }
export PATH="$MINGW_PREFIX/bin:/usr/bin:$PATH" # keep Windows paths: windres needs cmd.exe
here="$(cd "$(dirname "$0")" && pwd)"
deps="$(cd "$here/../.." && pwd)/.deps"
source_dir="$deps/ffmpeg-build/ffmpeg-7.1.1"
out="$deps/ffmpeg-build/out"
bin="$deps/ffmpeg-mini/bin"

if [ -f "$source_dir/ffbuild/config.mak" ]; then make -C "$source_dir" distclean >/dev/null; fi
rm -rf "$out"
# FFmpeg 7.1.1 predates the SVT-AV1 3.0 API. Skipped when the source is already patched.
if ! grep -q "SVT_AV1_CHECK_VERSION(3, 0, 0)" "$source_dir/libavcodec/libsvtav1.c"; then
    patch -d "$source_dir" -p1 < "$here/svtav1-3.patch"
fi
bash "$here/configure.sh"
make -C "$source_dir" -j"$(nproc)"
make -C "$source_dir" install

rm -rf "$bin"
mkdir -p "$bin"
cp "$out"/bin/*.exe "$out"/bin/*.dll "$bin/"
# Adds the MinGW runtime and codec DLLs the binaries import, then what those DLLs import themselves.
copied=1
while [ "$copied" = 1 ]; do
    copied=0
    for dll in $(objdump -p "$bin"/*.exe "$bin"/*.dll | awk '$1 == "DLL" && $2 == "Name:" { print $3 }' | sort -u); do
        if [ ! -e "$bin/$dll" ] && [ -e "$MINGW_PREFIX/bin/$dll" ]; then
            cp "$MINGW_PREFIX/bin/$dll" "$bin/"
            copied=1
        fi
    done
done

# License texts of FFmpeg and of the libraries shipped with it, copied into the app by package.ps1.
notices="$deps/release-notices/ffmpeg-7.1.1"
mkdir -p "$notices"
cp "$source_dir"/COPYING.* "$source_dir/LICENSE.md" "$notices/"
for name in dav1d opus svt-av1 libwebp zlib gcc libgcc libwinpthread winpthreads; do
    if [ -d "$MINGW_PREFIX/share/licenses/$name" ]; then
        mkdir -p "$notices/$name"
        cp -r "$MINGW_PREFIX/share/licenses/$name/." "$notices/$name/"
    fi
done
# Exact versions of what was linked, to find the matching sources.
pacman -Q | grep -E -- "-(x264|x265|libwebp|svt-av1|opus|dav1d|zlib|gcc|gcc-libs|winpthreads|libwinpthread)(-git)? " > "$notices/packages.txt"

# Run the checks without MinGW on PATH, so a missing DLL cannot hide behind the installed one.
export PATH="/usr/bin:/c/Windows/System32"
# Fail here rather than ship a build that silently loses a feature.
for kind in encoder filter; do
    available="$("$bin/ffmpeg.exe" -hide_banner "-${kind}s")"
    for name in $(sed -n "s/.*--enable-$kind=\([^ ]*\).*/\1/p" "$here/configure.sh" | tr ',' ' '); do
        echo "$available" | grep -q " $name " || { echo "Missing $kind: $name" >&2; exit 1; }
    done
done
"$bin/ffmpeg.exe" -hide_banner -decoders | grep -q " libdav1d " || { echo "Missing decoder: libdav1d" >&2; exit 1; }
echo "FFmpeg ready in $bin"
