#!/usr/bin/env python3
"""MALZ Hollow Purple. Build and render a vertical clip locally."""
import argparse
import json
import math
import os
from pathlib import Path
import shutil
import subprocess as sp
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
TRACKS = {"blue": (99, 165), "red": (136, 165), "purple": (164, 261)}
FFMPEG = ["ffmpeg", "-nostdin", "-loglevel", "error", "-y"]
STYLES = {
    "draft": (1, 540, "19"),
    "mobile": (2, 720, "21"),
    "full": (2, 1080, "15"),
}


def load_tracks(path):
    """Validate sparse positions and sample at 30 fps. Hold the end values."""
    points = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(points, dict) or set(points) != set(TRACKS):
        raise ValueError("Tracks harus berisi blue, red dan purple")
    samples = []
    for name, (begin, end) in TRACKS.items():
        rows = points[name]
        if not isinstance(rows, list) or not rows:
            raise ValueError(f"Track {name} masih kosong")
        previous = begin - 1
        for row in rows:
            if not isinstance(row, list) or len(row) != 3:
                raise ValueError(f"{name} memerlukan [frame, x, y]")
            frame, x, y = row
            if type(frame) is not int or not previous < frame <= end:
                raise ValueError(f"Urutkan frame {name} dari {begin} sampai {end} tanpa duplikat")
            if not all(type(v) in (float, int) and 0 <= v <= lim
                       for v, lim in ((x, 540), (y, 960))):
                raise ValueError(f"Koordinat di luar 540 × 960 pada {name}, frame {frame}")
            previous = frame

        i = 0
        for frame in range(begin, end + 1):
            while i + 1 < len(rows) and rows[i+1][0] <= frame:
                i += 1
            a, x, y = rows[i]
            b, u, v = rows[min(i+1, len(rows)-1)]
            t = max(0, (frame-a) / (b-a)) if a != b else 0
            samples.append(f"{x+(u-x)*t:.6f} {y+(v-y)*t:.6f}")
    return "\n".join(samples) + "\n"


def run(*args):
    sp.run(list(map(str, args)), check=True)


def prepare(args, work, width, height):
    size = f"{width}x{height}"
    raw = work / "source.rgb"
    pcm = work / "source.pcm"
    has_audio = False
    if args.demo:
        video_in = ["-f", "lavfi", "-i", f"color=c=0x101424:s={size}:r=30:d=11"]
    else:
        if not args.video.is_file():
            raise ValueError(f"Video tidak ditemukan di {args.video}")
        info = sp.check_output(["ffprobe", "-v", "error", "-show_streams",
                                "-of", "json", args.video])
        streams = json.loads(info)["streams"]
        if not any(s["codec_type"] == "video" for s in streams):
            raise ValueError("Berkas ini tidak punya stream video")
        has_audio = any(s["codec_type"] == "audio" for s in streams)
        video_in = ["-ss", str(args.start), "-i", args.video]
    vf = (f"fps=30,scale={width}:{height}:force_original_aspect_ratio=increase:"
          f"flags=lanczos,crop={width}:{height},setsar=1,tpad=stop_mode=clone:stop=302")
    run(*FFMPEG, *video_in, "-map", "0:v:0", "-an", "-vf", vf,
        "-frames:v", "302", "-pix_fmt", "rgb24", "-f", "rawvideo", raw)
    if raw.stat().st_size != width*height*3*302:
        raise ValueError("Frame input kosong. Periksa durasi dan --start.")
    if args.still is not None:
        return
    if has_audio and args.original:
        run(*FFMPEG, *video_in, "-t", "10.067", "-map", "0:a:0", "-ac", "1",
            "-af", "aresample=48000:async=1:first_pts=0", "-f", "f32le", pcm)
    if not pcm.exists() or not pcm.stat().st_size:
        pcm.write_bytes(bytes(48000*4*11))
    run(sys.executable, ROOT/"src/soundfx.py", pcm, work/"mix.wav", args.sfx, args.original)


def render(args, work, output):
    scale, dest_width, crf = STYLES[args.mode]
    width, height = 540*scale, 960*scale
    track_path = work / "tracks.txt"
    track_path.write_text(load_tracks(args.tracks), encoding="ascii")
    if shutil.disk_usage(work).free < 302*width*height*3 + 128_000_000:
        raise ValueError("Ruang sementara kurang. Coba --mode draft atau ganti TMPDIR.")
    print(f"Menyiapkan {args.mode} dengan {args.jobs} thread", flush=True)
    prepare(args, work, width, height)
    binary = work / "vfx"
    run("g++", "-std=c++17", "-ffast-math", "-O3", "-fopenmp", "-march=native",
        ROOT/"src/vfx.cpp", "-o", binary)
    renderer = [binary, str(scale), work/"source.rgb", track_path]
    dest = work / ("still.png" if args.still is not None else "movie.mp4")
    cmd = [*FFMPEG, "-f", "rawvideo", "-pixel_format", "rgb24", "-video_size",
           f"{width}x{height}", "-framerate", "30", "-i", "pipe:0"]
    if args.still is not None:
        renderer.append(str(args.still))
        cmd.extend(["-vf", f"scale={dest_width}:-2:flags=lanczos", "-frames:v", "1"])
    else:
        vf = (f"scale={dest_width}:-2:in_range=full:out_range=tv:"
              "out_color_matrix=bt709:flags=lanczos,format=yuv420p")
        cmd.extend(["-i", work/"mix.wav", "-map", "0:v:0", "-map", "1:a:0",
                    "-vf", vf, "-c:v", "libx264", "-preset", "veryfast", "-crf", crf,
                    "-threads", str(min(args.jobs, 4)), "-colorspace", "bt709",
                    "-color_primaries", "bt709", "-color_trc", "bt709",
                    "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart",
                    "-map_metadata", "-1"])
    env = dict(os.environ, OMP_NUM_THREADS=str(args.jobs))
    with sp.Popen(renderer, stdout=sp.PIPE, env=env) as proc:
        try:
            result = sp.run([*cmd, dest], stdin=proc.stdout)
        finally:
            proc.stdout.close()
        result.check_returncode()
        if proc.wait():
            raise RuntimeError(f"Renderer gagal dengan kode {proc.returncode}")
    if args.still is None:
        count = sp.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0",
                                 "-show_entries", "stream=nb_frames", "-of", "csv=p=0", dest])
        if count.strip() != b"320":
            raise RuntimeError("Hasil render tidak lengkap")
    output.parent.mkdir(parents=True, exist_ok=True)
    with dest.open("rb") as inp, output.open("xb") as out:
        shutil.copyfileobj(inp, out)
    print(f"Tersimpan di {output}")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("video", type=Path, nargs="?", help="Video sumber")
    cli.add_argument("--demo", action="store_true", help="Latar sintetis gelap tanpa rekaman")
    cli.add_argument("-o", "--output", type=Path, help="MP4 baru atau PNG untuk --still")
    cli.add_argument("--tracks", type=Path, default=ROOT/"presets/default.json",
                     help="Jalur titik dari editor.html")
    cli.add_argument("--start", type=float, default=0, help="Detik awal potongan video")
    cli.add_argument("--mode", choices=STYLES, default="draft")
    cli.add_argument("--jobs", type=int, default=min(os.cpu_count() or 1, 4), help="Thread CPU (1–16)")
    cli.add_argument("--still", type=int, help="Render satu frame hasil ke PNG, 0–319")
    cli.add_argument("--sfx", type=float, default=1, help="Level efek suara 0–2")
    cli.add_argument("--original", type=float, default=1, help="Level suara asli 0–2")
    args = cli.parse_args()
    if bool(args.video) == args.demo:
        cli.error("Pilih satu video atau --demo")
    if not (1 <= args.jobs <= 16 and 0 <= args.sfx <= 2 and 0 <= args.original <= 2):
        cli.error("Cek batas --jobs, --sfx dan --original")
    if not math.isfinite(args.start) or args.start < 0 or (args.demo and args.start):
        cli.error("--start hanya berlaku untuk video dan harus >= 0")
    if args.still is not None and not 0 <= args.still < 320:
        cli.error("--still harus di antara 0 dan 319")
    ext = ".png" if args.still is not None else ".mp4"
    target = args.output or Path("output") / ("hollow-purple-" + args.mode + ext)
    if target.suffix.lower() != ext or target.exists():
        cli.error(f"Gunakan nama {ext} baru. File lama tidak akan ditimpa.")
    for command in ("ffmpeg", "ffprobe", "g++"):
        if shutil.which(command) is None:
            cli.error(f"{command} belum terpasang")
    try:
        with tempfile.TemporaryDirectory(prefix="malz-vfx-") as folder:
            render(args, Path(folder), target)
    except (OSError, ValueError, sp.CalledProcessError, RuntimeError) as err:
        cli.exit(1, f"Gagal. {err}\n")


if __name__ == "__main__":
    main()
