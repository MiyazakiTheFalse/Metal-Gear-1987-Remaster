"""Deterministic, original, periodic technical surface maps; no external dependencies.

The supplied albedo artwork is never rewritten. Data maps are regenerated in
Saved/PBRSource (not committed binaries). Bump VERSION when changing recipes.
"""
import argparse
import hashlib
import math
import random
import struct
import zlib
from pathlib import Path

VERSION = 1
SIZE = 512
# material: albedo, relief family, roughness range, metallic, repeats/m
SURFACES = {
    "M_Concrete": ("concrete_albedo_v1", "concrete", (.72, .94), 0, 1.0),
    "M_Steel": ("steel_albedo_v1", "steel", (.32, .55), 1, 1.6),
    "M_PaintedSteel": ("steel_albedo_v1", "steel", (.46, .72), 0, 1.6),
    "M_Rust": ("steel_albedo_v1", "rust", (.78, .96), 0, 1.6),
    "M_Ripstop": ("ripstop_v1", "fabric", (.74, .91), 0, 4.0),
}
# Frequency, amplitude, fixed seed; two scales avoid white-noise shimmer.
RELIEF = {
    "concrete": ((8, .40, 31), (32, .35, 32), (96, .25, 33)),
    "steel": ((8, .25, 41), (24, .35, 42), (64, .40, 43)),
    "rust": ((8, .37, 51), (32, .38, 52), (96, .25, 53)),
    "fabric": ((8, .25, 61), (32, .75, 62)),
}
STRENGTH = {"concrete": 1.15, "steel": .52, "rust": 1.40, "fabric": .65}


def normal_name(family):
    return f"T_PBR_{family}_N_v{VERSION}"


def orm_name(material):
    return f"T_PBR_{material.removeprefix('M_')}_ORM_v{VERSION}"


def byte(value):
    return max(0, min(255, round(255 * value)))


def periodic_noise(size, frequency, seed):
    rng = random.Random(seed)
    grid = [rng.random() for _ in range(frequency * frequency)]
    coords = []
    for pixel in range(size):
        pos = pixel * frequency / size
        start = int(pos)
        t = pos - start
        coords.append((start, (start + 1) % frequency, t*t*(3-2*t)))
    result = []
    for y0, y1, ty in coords:
        for x0, x1, tx in coords:
            a = grid[y0*frequency+x0]*(1-tx) + grid[y0*frequency+x1]*tx
            b = grid[y1*frequency+x0]*(1-tx) + grid[y1*frequency+x1]*tx
            result.append(a*(1-ty) + b*ty)
    return result


def height_field(family, size=SIZE):
    height = [0.0] * (size * size)
    for frequency, amplitude, seed in RELIEF[family]:
        values = periodic_noise(size, frequency, seed)
        for i, value in enumerate(values):
            height[i] += value*amplitude
    if family == "fabric":
        # Crossed periodic threads, soft enough to survive filtered mips.
        weave = [math.sin(math.tau * 48*x/size) for x in range(size)]
        for y in range(size):
            for x in range(size):
                height[y*size+x] = .65*height[y*size+x] + .35*(weave[x]*weave[y]+1)*.5
    return height


def normal_pixels(height, size, strength):
    if len(height) != size*size:
        raise ValueError("Invalid height map dimensions")
    pixels = bytearray()
    for y in range(size):
        for x in range(size):
            # Pixel rows increase along +V, so encode the normal in the
            # texture's U/V tangent basis (Unreal / DirectX convention).
            dx = -(height[y*size+(x+1)%size] - height[y*size+(x-1)%size])*strength
            dy = -(height[((y+1)%size)*size+x] - height[((y-1)%size)*size+x])*strength
            inv = 1/math.sqrt(1 + dx*dx + dy*dy)
            pixels.extend((byte(.5+.5*dx*inv), byte(.5+.5*dy*inv), byte(.5+.5*inv)))
    return bytes(pixels)


def orm_pixels(size, lo, hi, metallic, seed):
    coarse = periodic_noise(size, 16, seed)
    fine = periodic_noise(size, 64, seed+100)
    pixels = bytearray()
    for a, b in zip(coarse, fine):
        roughness = lo+(hi-lo)*(.7*a+.3*b)
        # AO stays neutral: no geometry occlusion baked into reusable tiles.
        pixels.extend((255, byte(roughness), byte(metallic)))
    return bytes(pixels)


def png_rgb(size, pixels):
    if len(pixels) != size*size*3:
        raise ValueError("Expected RGB pixels")
    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag+data) & 0xffffffff))
    rows = b"".join(b"\x00"+pixels[i:i+size*3]
                    for i in range(0, len(pixels), size*3))
    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows, 6)) + chunk(b"IEND", b""))


def generate(directory):
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    maps = {}
    def write(name, kind, pixels):
        data = png_rgb(SIZE, pixels)
        path = directory / (name + ".png")
        if not path.is_file() or path.read_bytes() != data:
            path.write_bytes(data)
        maps[name] = {"kind": kind, "path": str(path),
                      "sha256": hashlib.sha256(data).hexdigest(), "size": SIZE}
    for family, strength in STRENGTH.items():
        write(normal_name(family), "normal", normal_pixels(height_field(family), SIZE, strength))
    for index, (material, (_, _, (lo, hi), metal, _)) in enumerate(SURFACES.items()):
        write(orm_name(material), "orm", orm_pixels(SIZE, lo, hi, metal, 100+index))
    return maps


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path(__file__).resolve().parents[1] /
                        "unreal/MGRemaster/Saved/PBRSource")
    args = parser.parse_args()
    print(f"Generated {len(generate(args.output))} original {SIZE}px technical maps in {args.output}")
