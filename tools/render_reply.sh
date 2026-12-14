#!/usr/bin/env bash
# From the repository root, with Blender 4.3, FFmpeg (libass), g++.
set -eu
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
frames=${OUTPUT:-$work/frames}
if [ ! -f "$frames/086.jpg" ]; then
    OUTPUT="$frames" blender -b --python-exit-code 1 -P tools/foreman_shot.py
fi
g++ -O2 -std=c++17 tools/test_sixth.cpp -o "$work/score"
"$work/score" docs/audio/Sixth-light.wav "$work/insert.wav"
cat >"$work/len.srt" <<'SUB'
1
00:00:00,000 --> 00:00:01,120
The rail falls quiet.

2
00:00:01,120 --> 00:00:02,250
[Two bells answer from the cab]

3
00:00:02,250 --> 00:00:05,800
Len   /   My girl used to play the last two from the kitchen window.
SUB
ffmpeg -loglevel error -y -framerate 15 -i "$frames/%03d.jpg" -i "$work/insert.wav" \
    -vf "format=yuv444p,gblur=sigma=1.4,hqdn3d=12:9:6:6,unsharp=5:5:0.55,pad=720:406:0:41:black,subtitles=$work/len.srt:force_style='FontName=DejaVu Sans,FontSize=12,MarginV=8,Outline=1'" \
    -t 5.8 -c:v libx264 -crf 26 -preset fast -pix_fmt yuv420p -c:a aac -movflags +faststart docs/art/Len-reply.mp4
