# FFmpeg minimal build (ClipForge)

ClipForge ships a trimmed FFmpeg 7.1.1 (shared build, GPLv3) compiled with MSYS2 UCRT64 (MinGW-w64 on the Universal C Runtime, part of Windows 10 and 11). MSYS2 no longer builds x264 for its old MINGW64 environment.
It only contains the encoders/filters ClipForge uses (see `configure.sh`).

* Source: https://ffmpeg.org/releases/ffmpeg-7.1.1.tar.xz, with one patch applied by `build.sh`: `svtav1-3.patch` (two calls in `libavcodec/libsvtav1.c` adapted to SVT-AV1 3.0 and later).
* Linked libraries: x264 (GPLv2+), x265 (GPLv2+), libwebp (BSD-3-Clause), SVT-AV1 (BSD-3-Clause-Clear + AOMedia patent license 1.0), Opus (BSD-3-Clause), dav1d (BSD-2-Clause), zlib, plus the MinGW-w64 runtime (libgcc, libstdc++, winpthread; GCC runtime exception / MIT-like).
  Packages used: `mingw-w64-ucrt-x86_64-*`, with the exact versions written to `licenses/FFmpeg/packages.txt` (sources via MSYS2 PKGBUILDs: https://github.com/msys2/MINGW-packages).
* SVT-AV1 + Opus encode the .cfclip "Compression haute" (AV1); dav1d decodes AV1 for thumbnails, frame captures and exports. Builds made before these were added still work: high compression then falls back to keeping the video as recorded.
* Rebuild: put the unpacked sources in `.deps/ffmpeg-build/ffmpeg-7.1.1`, then run `build.sh` in an MSYS2 UCRT64 shell. It configures (`configure.sh`), compiles, fills `.deps/ffmpeg-mini/bin` with the binaries and their DLLs, and fails if dav1d or any encoder or filter listed in `configure.sh` is missing.
* If ClipForge starts using a new encoder/filter, add it to the `--enable-encoder` / `--enable-filter` lists and rebuild.
* CI and releases build it the same way (`.github/actions/ffmpeg-mini`), cached until this folder changes (Markdown files aside); a new build is kept 7 days as the `ffmpeg-mini` artifact of the run. The source archive is checked against a pinned SHA-256.
