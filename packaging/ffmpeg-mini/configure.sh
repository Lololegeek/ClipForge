export PATH="$MINGW_PREFIX/bin:/usr/bin"
export PKG_CONFIG_PATH="$MINGW_PREFIX/lib/pkgconfig"
deps="$(cd "$(dirname "$0")/../.." && pwd)/.deps"
cd "$deps/ffmpeg-build/ffmpeg-7.1.1" || exit 1
./configure --prefix="$deps/ffmpeg-build/out" --target-os=mingw32 --arch=x86_64 \
 --enable-gpl --enable-version3 --enable-shared --disable-static \
 --disable-doc --disable-debug --disable-network --disable-autodetect --disable-ffplay --disable-avdevice \
 --disable-encoders --disable-filters --disable-hwaccels --disable-indevs --disable-outdevs --disable-protocols \
 --enable-protocol=file,pipe,concat,subfile \
 --enable-zlib --enable-libx264 --enable-libx265 --enable-libwebp --enable-libsvtav1 --enable-libopus --enable-libdav1d \
 --enable-encoder=wrapped_avframe,rawvideo,pcm_s16le,pcm_u8,libx264,libx265,libwebp_anim,libwebp,aac,libsvtav1,libopus,gif,png,mjpeg,pcm_s16le,pcm_f32le,pcm_s16be \
 --enable-filter=scale,overlay,split,asplit,palettegen,paletteuse,loudnorm,aresample,aformat,format,anull,null,trim,atrim,setpts,asetpts,amix,volume,fps,crop,pad,transpose,hflip,vflip,movie,color,copy,acopy,anullsrc,nullsink,anullsink,buffer,buffersink,abuffer,abuffersink,setsar,setdar,concat,adelay,afade,fade,format,pan,amerge,atempo,areverse,reverse,volumedetect,showinfo,thumbnail,select,aselect \
 --extra-cflags="-O2" --extra-ldflags="-static-libgcc" --pkg-config-flags="--static"
status=$?
echo CONFIGURED $status
exit $status
