#!/usr/bin/env bash
# From the repository root, with Blender 4.3, FFmpeg (libass), g++.
set -eu
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
frames=${OUTPUT:-$work/frames}
if [ ! -f "$frames/119.jpg" ]; then
    OUTPUT="$frames" blender -b --python-exit-code 1 -P tools/foreman_shot.py
fi
g++ -O2 -std=c++17 tools/test_manifest.cpp -o "$work/check"
"$work/check" "$work/insert.pcm"
cat >"$work/len.srt" <<'SUB'
1
00:00:00,000 --> 00:00:01,000
[Lift brake engages]

2
00:00:01,000 --> 00:00:04,000
LEN    They told you this was a rescue operation?

3
00:00:04,000 --> 00:00:06,500
VALE    That's my name.

4
00:00:06,500 --> 00:00:10,000
LEN    Then why did they send it to me yesterday?
SUB
ffmpeg -loglevel error -y -framerate 12 -i "$frames/%03d.jpg" -f s16le -ar 24000 -ac 1 -i "$work/insert.pcm" \
    -vf "format=yuv444p,gblur=sigma=1.05,hqdn3d=10:8:5:4,unsharp=5:5:0.55,pad=720:406:0:41:black,subtitles=$work/len.srt:force_style='FontName=DejaVu Sans,FontSize=13,MarginV=8,Outline=1'" \
    -t 10 -c:v libx264 -crf 26 -preset fast -pix_fmt yuv420p -c:a aac -movflags +faststart docs/art/Transfer-047.mp4
