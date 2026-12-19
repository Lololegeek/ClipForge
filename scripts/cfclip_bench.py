"""Measures how much smaller ClipForge clips get when re-encoded for the .cfclip format.

For each clip: size, encoding speed, and SSIM/PSNR of every candidate against the clip itself (and against
a lossless reference when one is given). Nothing is modified: results go to a CSV and a summary table.

Usage (Python 3.10+, ffmpeg/ffprobe on PATH or --ffmpeg DIR):
  python scripts/cfclip_bench.py "D:/Clips/Replay 2026-12-01 21-03-11.mp4" [more clips...] --out bench
  python scripts/cfclip_bench.py --reference ref.mkv --simulate-replay --out bench
      (--simulate-replay first encodes the reference like a replay: H.264 CBR 16 Mbit/s with filler)

Candidates (edit CANDIDATES below to add hardware encoders such as hevc_amf, av1_nvenc):
  repack   : same video, MKV container, CBR filler removed (lossless)
  x265 crf : HEVC on the processor
  svtav1   : AV1 on the processor (SVT-AV1)
"""
import argparse
import csv
import json
import os
import re
import shutil
import subprocess
import sys
import time

CANDIDATES = [
    # (label, video args)
    ("x265 crf 22", ["-c:v", "libx265", "-preset", "fast", "-crf", "22", "-x265-params", "log-level=error"]),
    ("x265 crf 24", ["-c:v", "libx265", "-preset", "fast", "-crf", "24", "-x265-params", "log-level=error"]),
    ("x265 crf 26", ["-c:v", "libx265", "-preset", "fast", "-crf", "26", "-x265-params", "log-level=error"]),
    ("x265 crf 28", ["-c:v", "libx265", "-preset", "fast", "-crf", "28", "-x265-params", "log-level=error"]),
    ("svtav1 p8 crf 30", ["-c:v", "libsvtav1", "-preset", "8", "-crf", "30"]),
    ("svtav1 p8 crf 34", ["-c:v", "libsvtav1", "-preset", "8", "-crf", "34"]),
    ("svtav1 p8 crf 38", ["-c:v", "libsvtav1", "-preset", "8", "-crf", "38"]),
    ("svtav1 p8 crf 42", ["-c:v", "libsvtav1", "-preset", "8", "-crf", "42"]),
    ("svtav1 p6 crf 34", ["-c:v", "libsvtav1", "-preset", "6", "-crf", "34"]),
    ("svtav1 p10 crf 34", ["-c:v", "libsvtav1", "-preset", "10", "-crf", "34"]),
    # Graphics card encoders: skipped automatically when this FFmpeg or this PC does not have them.
    ("hevc_amf qp 22", ["-c:v", "hevc_amf", "-rc", "cqp", "-qp_i", "22", "-qp_p", "22", "-quality", "quality"]),
    ("hevc_amf qp 26", ["-c:v", "hevc_amf", "-rc", "cqp", "-qp_i", "26", "-qp_p", "26", "-quality", "quality"]),
    ("hevc_amf qp 30", ["-c:v", "hevc_amf", "-rc", "cqp", "-qp_i", "30", "-qp_p", "30", "-quality", "quality"]),
    ("av1_amf qp 34", ["-c:v", "av1_amf", "-rc", "cqp", "-qp_i", "34", "-qp_p", "34", "-quality", "quality"]),
    ("hevc_nvenc cq 26", ["-c:v", "hevc_nvenc", "-rc", "vbr", "-cq", "26", "-b:v", "0", "-preset", "p6"]),
    ("av1_nvenc cq 34", ["-c:v", "av1_nvenc", "-rc", "vbr", "-cq", "34", "-b:v", "0", "-preset", "p6"]),
]

FFMPEG = "ffmpeg"
FFPROBE = "ffprobe"


def run(args, **kw):
    return subprocess.run(args, check=True, capture_output=True, text=True, **kw)


def probe(path):
    out = run([FFPROBE, "-v", "error", "-show_format", "-show_streams", "-of", "json", path]).stdout
    return json.loads(out)


def frame_rate(info):
    for s in info["streams"]:
        if s["codec_type"] == "video":
            num, den = s["avg_frame_rate"].split("/")
            return float(num) / float(den or 1)
    return 60.0


def video_bytes(path):
    """Bytes of the first video stream (audio excluded), from packet sizes."""
    out = run([FFPROBE, "-v", "error", "-select_streams", "v:0", "-show_entries", "packet=size", "-of", "csv=p=0",
               path]).stdout
    return sum(int(x) for x in out.split() if x.strip().isdigit())


def compare(distorted, reference):
    """Mean SSIM (all planes) and PSNR (average) of distorted against reference, frame by frame.
    Timestamps are renumbered from the frame index: MKV rounds them to the millisecond, which would
    otherwise pair the wrong frames at 60 fps."""
    res = subprocess.run([FFMPEG, "-hide_banner", "-nostdin", "-i", distorted, "-i", reference, "-lavfi",
                          "[0:v]settb=1/60,setpts=N,split[a][c];[1:v]settb=1/60,setpts=N,split[b][d];"
                          "[a][b]ssim=eof_action=endall;[c][d]psnr=eof_action=endall",
                          "-f", "null", "-"], capture_output=True, text=True)
    ssim = re.search(r"SSIM Y:([\d.]+).*All:([\d.]+)", res.stderr)
    psnr = re.search(r"PSNR y:([\d.inf]+).*average:([\d.inf]+)", res.stderr)
    if not ssim or not psnr:
        raise RuntimeError("comparison failed: " + res.stderr[-800:])
    return float(ssim.group(1)), float(ssim.group(2)), float(psnr.group(2))


def simulate_replay(reference, out):
    """Encodes like ClipForge's default replay: H.264 1080p60 CBR 16 Mbit/s, 2 s GOP, no B-frames, filler
    data so the bitrate stays constant (as OBS does in CBR), AAC 192 kbit/s."""
    run([FFMPEG, "-v", "error", "-nostdin", "-y", "-i", reference, "-map", "0:v:0", "-map", "0:a?", "-c:v", "libx264",
         "-preset", "veryfast", "-b:v", "16M", "-minrate", "16M", "-maxrate", "16M", "-bufsize", "16M", "-x264-params",
         "nal-hrd=cbr:force-cfr=1:bframes=0:keyint=120:min-keyint=120:scenecut=0", "-pix_fmt", "yuv420p",
         "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", out])


def bench(clip, reference, workdir, rows):
    name = os.path.splitext(os.path.basename(clip))[0]
    info = probe(clip)
    duration = float(info["format"]["duration"])
    fps = frame_rate(info)
    gop = str(round(fps * 5))
    size = os.path.getsize(clip)
    base = {"clip": name, "duration_s": round(duration, 2)}
    ref_scores = compare(clip, reference) if reference else (None, None, None)
    rows.append({**base, "candidate": "original", "size_mb": round(size / 1e6, 2), "ratio": 1.0,
                 "video_mb": round(video_bytes(clip) / 1e6, 2), "encode_fps": "",
                 "ssim_vs_orig": 1.0, "psnr_vs_orig": "", "ssim_vs_ref": ref_scores[1], "psnr_vs_ref": ref_scores[2]})
    print(f"\n== {name}: {size / 1e6:.1f} MB, {duration:.1f} s", flush=True)

    jobs = [("repack (filler removed)", ["-c:v", "copy", "-bsf:v", "filter_units=remove_types=12"], ["-c:a", "copy"])]
    jobs += [(label, args + ["-pix_fmt", "yuv420p", "-g", gop], ["-c:a", "libopus", "-b:a", "128k"])
             for label, args in CANDIDATES]
    for label, vargs, aargs in jobs:
        out = os.path.join(workdir, f"{name} - {label}.mkv".replace(" ", "_"))
        t0 = time.time()
        try:
            run([FFMPEG, "-v", "error", "-nostdin", "-y", "-i", clip, "-map", "0:v:0", "-map", "0:a?"] + vargs + aargs
                + ["-f", "matroska", out])
        except subprocess.CalledProcessError as e:
            print(f"  {label}: skipped ({e.stderr.strip()[-200:]})")
            continue
        elapsed = time.time() - t0
        osize = os.path.getsize(out)
        y, ssim, psnr = compare(out, clip)
        r = compare(out, reference) if reference else (None, None, None)
        row = {**base, "candidate": label, "size_mb": round(osize / 1e6, 2), "ratio": round(osize / size, 3),
               "video_mb": round(video_bytes(out) / 1e6, 2),
               "encode_fps": round(duration * fps / elapsed, 1), "ssim_vs_orig": round(ssim, 5),
               "psnr_vs_orig": round(psnr, 2), "ssim_vs_ref": r[1] and round(r[1], 5),
               "psnr_vs_ref": r[2] and round(r[2], 2)}
        rows.append(row)
        print(f"  {label:26} {osize / 1e6:7.1f} MB  {100 * osize / size:5.1f} %  SSIM {ssim:.4f}  "
              f"PSNR {psnr:5.2f} dB  {row['encode_fps']} img/s", flush=True)
        if not args.keep:
            os.remove(out)


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("clips", nargs="*")
    p.add_argument("--reference", help="lossless source of the clip(s), for --simulate-replay or a second score")
    p.add_argument("--simulate-replay", action="store_true")
    p.add_argument("--ffmpeg", help="folder holding ffmpeg and ffprobe")
    p.add_argument("--out", default="cfclip-bench")
    p.add_argument("--keep", action="store_true", help="keep the encoded files")
    args = p.parse_args()
    if args.ffmpeg:
        FFMPEG = os.path.join(args.ffmpeg, "ffmpeg")
        FFPROBE = os.path.join(args.ffmpeg, "ffprobe")
    if not shutil.which(FFMPEG) or not shutil.which(FFPROBE):
        sys.exit("ffmpeg/ffprobe introuvables : ajoutez-les au PATH ou passez --ffmpeg.")
    os.makedirs(args.out, exist_ok=True)
    clips = list(args.clips)
    if args.simulate_replay:
        if not args.reference:
            sys.exit("--simulate-replay demande --reference.")
        replay = os.path.join(args.out, os.path.splitext(os.path.basename(args.reference))[0] + " replay.mp4")
        simulate_replay(args.reference, replay)
        clips.append(replay)
    if not clips:
        sys.exit("Donnez au moins un clip.")
    rows = []
    for c in clips:
        bench(c, args.reference, args.out, rows)
    path = os.path.join(args.out, "results.csv")
    with open(path, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        w.writeheader()
        w.writerows(rows)
    print(f"\nRésultats : {path}")
