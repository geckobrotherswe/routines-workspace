#!/bin/bash
# render.sh [fps] [width] [output] - renders picture and score from nothing, then muxes them. ffmpeg is used only as the encoder.
set -e
cd "$(dirname "$0")"; FPS=${1:-30}; WID=${2:-1920}; OUT=${3:-opus-5.6-trailer.mp4}; B=${BUILD:-build}; ./build.sh "$PWD/${B#$PWD/}" 
HEI=$((WID * 9 / 16)); N=$(awk "BEGIN{print int(88.5*$FPS)}"); SEG=${SEG:-60}; case "$OUT" in *.mov) AC="-c:a pcm_s24le";; *) AC="-c:a aac -b:a 320k";; esac; RATE=${RATE:-$((WID > 1920 ? 45 : FPS > 30 ? 14 : 9))}; mkdir -p $B/seg-$WID-$FPS; export TERRAIN_CACHE=$PWD/${B#$PWD/}/terrain.bin
$B/score $B/score.wav; $B/trailer 64 1 $FPS $((25 * FPS)) $((25 * FPS + 1)) > /dev/null 2>&1      # bake the mountains once
one() { f=$(printf "$B/seg-$WID-$FPS/%05d.mkv" $1); [ -f "$f" ] && return; e=$(( $1 + SEG < N ? $1 + SEG : N ))
  NT=2 $B/trailer $WID 2 $FPS $1 $e 2>/dev/null | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s ${WID}x$HEI -r $FPS -i - -c:v libx264 -preset veryfast -crf 6 -pix_fmt yuv444p "$f.tmp.mkv" && mv "$f.tmp.mkv" "$f"; }
export -f one; export B SEG N WID HEI FPS
seq 0 $SEG $((N - 1)) | xargs -P ${JOBS:-2} -I{} bash -c 'one {}'
for f in $B/seg-$WID-$FPS/*.mkv; do echo "file '$(basename $f)'"; done > $B/seg-$WID-$FPS/list.txt
ffmpeg -v error -y -f concat -safe 0 -i $B/seg-$WID-$FPS/list.txt -i $B/score.wav -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" -c:v libx264 -preset slow -crf 18 -maxrate ${RATE}M -bufsize $((RATE * 2))M -colorspace bt709 -color_primaries bt709 -color_trc bt709 $AC -movflags +faststart -shortest "$OUT"
echo "done: $OUT"
