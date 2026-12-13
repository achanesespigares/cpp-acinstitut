# Compara los colores de una imagen PPM de texto (P3) con los de una binaria (P6).
# Uso: python3 compara.py escena.ppm rapido.ppm
import sys
p3 = open(sys.argv[1], "rb").read().split()
assert p3[0] == b"P3"
a = bytes(int(x) for x in p3[4:])
d = open(sys.argv[2], "rb").read()
cab = b"P6\n640 360\n255\n"
assert d.startswith(cab)
print("P3:", len(a), "bytes de color; P6:", len(d[len(cab):]), "; iguales:", a == d[len(cab):])
