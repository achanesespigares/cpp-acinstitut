# Compares the colors of a text PPM image (P3) with those of a binary one (P6).
# Usage: python3 compare.py scene.ppm fast.ppm
import sys
p3 = open(sys.argv[1], "rb").read().split()
assert p3[0] == b"P3"
a = bytes(int(x) for x in p3[4:])
d = open(sys.argv[2], "rb").read()
header = b"P6\n640 360\n255\n"
assert d.startswith(header)
print("P3:", len(a), "bytes of color; P6:", len(d[len(header):]), "; the same:", a == d[len(header):])
