"""Check the OpenCV entry points with lossless PPM/PGM images."""

from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


def gray(pixel):
    # PPM orders the channels as RGB. OpenCV loads BGR internally.
    return min(255, sum((v * w + 16384) >> 15
                        for v, w in zip(pixel, (9798, 19235, 3736))))


def verify(gray_bin, median_bin):
    with TemporaryDirectory() as temp:
        root = Path(temp)
        src = root / "in.ppm"
        for executable in (gray_bin, median_bin):
            assert subprocess.run([executable]).returncode == 2
            assert subprocess.run([executable, src, root / "out.png"]).returncode == 1

        for width, height in [(1, 1), (13, 3), (37, 33)]:
            pixels = [bytes((i * k + k * k) % 256 for k in (7, 13, 17))
                      for i in range(width * height)]
            size = f"{width} {height}\n255\n".encode()
            src.write_bytes(b"P6\n" + size + b"".join(pixels))
            mono = root / "gray.pgm"
            median = root / "median.ppm"
            subprocess.run([gray_bin, src, mono], check=True)
            subprocess.run([median_bin, src, median], check=True)
            assert mono.read_bytes() == b"P5\n" + size + bytes(map(gray, pixels))

            filtered = pixels.copy()
            for y in range(1, height - 1):
                for x in range(1, width - 1):
                    i = y * width + x
                    window = [pixels[i + r * width + c]
                              for r in (-1, 0, 1) for c in (-1, 0, 1)]
                    filtered[i] = bytes(sorted(channel)[4] for channel in zip(*window))
            assert median.read_bytes() == b"P6\n" + size + b"".join(filtered)


if __name__ == "__main__":
    verify(*sys.argv[1:])
