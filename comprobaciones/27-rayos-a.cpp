// Comprobación del capítulo 27: los datos de las secciones y de los ejercicios.
// Cada imagen se resume con una huella FNV-1a de sus bytes (la misma en cualquier máquina).
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <print>
#include <thread>
#include <vector>

struct Vec3 {
    double x;
    double y;
    double z;
};

Vec3 operator+(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 operator-(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 operator*(double k, Vec3 a) {
    return {k * a.x, k * a.y, k * a.z};
}

double punto(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unitario(Vec3 a) {
    return (1 / std::sqrt(punto(a, a))) * a;
}

struct Rayo {
    Vec3 origen;
    Vec3 direccion;
};

struct Esfera {
    Vec3 centro;
    double radio;
    Vec3 color;
    double espejo;
};

double umbral = 1e-9;  // ejercicio 2: con 0, la esfera se tapa a sí misma

std::optional<double> choca(const Rayo& r, const Esfera& e) {
    const Vec3 oc = r.origen - e.centro;
    const double b = punto(oc, r.direccion);
    const double c = punto(oc, oc) - e.radio * e.radio;
    const double d = b * b - c;
    if (d < 0) {
        return std::nullopt;
    }
    const double t = -b - std::sqrt(d);
    if (t < umbral) {
        return std::nullopt;
    }
    return t;
}

struct Opciones {
    bool separa_sombra = true;            // ejercicio 2: sin el 1e-6 * n
    std::vector<Vec3> luces{{-3, 5, 1}};  // ejercicio 3: dos focos
    int rebotes = 0;                      // sección 8 y ejercicio 8
};

Vec3 color(const Rayo& r, const std::vector<Esfera>& escena, const Opciones& o, int rebotes, bool* fondo = nullptr) {
    std::optional<double> cerca;
    std::size_t cual = 0;
    for (std::size_t i = 0; i < escena.size(); i++) {
        const std::optional<double> t = choca(r, escena[i]);
        if (t && (!cerca || *t < *cerca)) {
            cerca = t;
            cual = i;
        }
    }
    if (!cerca) {
        if (fondo) {
            *fondo = true;
        }
        return {0.02, 0.02, 0.05};
    }
    const Esfera& e = escena[cual];
    const Vec3 p = r.origen + *cerca * r.direccion;
    const Vec3 n = unitario(p - e.centro);
    double total = 0;
    for (const Vec3& luz : o.luces) {
        const Vec3 hacia_luz = unitario(luz - p);
        double brillo = std::max(0.0, punto(n, hacia_luz));
        const Rayo sombra{o.separa_sombra ? p + 1e-6 * n : p, hacia_luz};
        const double hasta_luz = std::sqrt(punto(luz - p, luz - p));
        for (const Esfera& otra : escena) {
            const std::optional<double> t = choca(sombra, otra);
            if (t && *t < hasta_luz) {
                brillo = 0;
            }
        }
        total += brillo / static_cast<double>(o.luces.size());
    }
    const Vec3 propio = (0.1 + 0.9 * total) * e.color;
    if (e.espejo == 0 || rebotes == 0) {
        return propio;
    }
    const Vec3 rebote = r.direccion - 2 * punto(r.direccion, n) * n;
    const Vec3 reflejo = color({p + 1e-6 * n, rebote}, escena, o, rebotes - 1);
    return (1 - e.espejo) * propio + e.espejo * reflejo;
}

int byte(double c) {
    return static_cast<int>(255 * std::clamp(c, 0.0, 1.0));
}

const int ancho = 640;
const int alto = 360;

std::vector<Esfera> escena_base(double espejo) {
    return {
        {{0, -1000, 0}, 1000, {0.6, 0.45, 0.3}, 0},
        {{-1.4, 0.7, 4.2}, 0.7, {0.85, 0.15, 0.2}, 0},
        {{0, 1, 5}, 1, {0.95, 0.85, 0.3}, espejo},
        {{1.3, 0.5, 3.6}, 0.5, {0.2, 0.4, 0.9}, 0},
    };
}

struct Imagen {
    std::vector<unsigned char> bytes;
    int fondo_arriba = 0;
    int fondo_abajo = 0;
};

// muestras: 1 (un rayo por píxel) o 2 (2 × 2 rayos, ejercicio 5); gamma: ejercicio 4.
Imagen pinta(const std::vector<Esfera>& escena, const Opciones& o, int muestras = 1, bool gamma = false, int hilos = 1) {
    std::vector<Vec3> px(ancho * alto);
    std::vector<char> es_fondo(ancho * alto, 0);
    const Vec3 ojo{0, 1, 0};
    const auto filas = [&px, &es_fondo, &escena, &o, muestras, ojo](int primera, int salto) {
        for (int fila = primera; fila < alto; fila += salto) {
            for (int col = 0; col < ancho; col++) {
                Vec3 suma{0, 0, 0};
                bool fondo = false;
                for (int sy = 0; sy < muestras; sy++) {
                    for (int sx = 0; sx < muestras; sx++) {
                        const double dx = (sx + 0.5) / muestras;
                        const double dy = (sy + 0.5) / muestras;
                        const double x = (2 * (col + dx) / ancho - 1) * ancho / alto;
                        const double y = 1 - 2 * (fila + dy) / alto;
                        suma = suma + color(Rayo{ojo, unitario({x, y, 1.5})}, escena, o, o.rebotes, &fondo);
                    }
                }
                px[fila * ancho + col] = (1.0 / (muestras * muestras)) * suma;
                es_fondo[fila * ancho + col] = fondo;
            }
        }
    };
    {
        std::vector<std::jthread> h;
        for (int k = 0; k < hilos; k++) {
            h.emplace_back([&filas, k, hilos] { filas(k, hilos); });
        }
    }
    Imagen im;
    for (std::size_t i = 0; i < px.size(); i++) {
        for (const double c : {px[i].x, px[i].y, px[i].z}) {
            im.bytes.push_back(static_cast<unsigned char>(byte(gamma ? std::sqrt(c) : c)));
        }
        if (es_fondo[i]) {
            (static_cast<int>(i) / ancho < alto / 2 ? im.fondo_arriba : im.fondo_abajo)++;
        }
    }
    return im;
}

std::uint64_t huella(const std::vector<unsigned char>& b) {
    std::uint64_t h = 14695981039346656037ULL;
    for (const unsigned char c : b) {
        h = (h ^ c) * 1099511628211ULL;
    }
    return h;
}

int distintos(const Imagen& a, const Imagen& b) {
    int n = 0;
    for (std::size_t i = 0; i < a.bytes.size(); i += 3) {
        n += a.bytes[i] != b.bytes[i] || a.bytes[i + 1] != b.bytes[i + 1] || a.bytes[i + 2] != b.bytes[i + 2];
    }
    return n;
}

double media(const Imagen& a) {
    double s = 0;
    for (const unsigned char c : a.bytes) {
        s += c;
    }
    return s / static_cast<double>(a.bytes.size());
}

int main() {
    const Opciones normal;
    const Imagen base = pinta(escena_base(0), normal);
    std::println("base: huella {:016x}, media {:.1f}", huella(base.bytes), media(base));
    std::println("sección 7: píxeles de fondo arriba {} y abajo {}, de {} en cada mitad", base.fondo_arriba, base.fondo_abajo, ancho * alto / 2);
    std::println("sección 7: con 2 hilos alternos, igual: {}; con 4 hilos, igual: {}", pinta(escena_base(0), normal, 1, false, 2).bytes == base.bytes,
                 pinta(escena_base(0), normal, 1, false, 4).bytes == base.bytes);

    std::println("== sección 8 y ejercicio 8: espejos");
    for (const int rebotes : {0, 1, 3, 10}) {
        Opciones o;
        o.rebotes = rebotes;
        const Imagen im = pinta(escena_base(0.7), o);
        std::println("rebotes {}: huella {:016x}, igual que sin espejos: {}, distintos de 3 rebotes: {}", rebotes, huella(im.bytes), im.bytes == base.bytes,
                     distintos(im, pinta(escena_base(0.7), [] { Opciones x; x.rebotes = 3; return x; }())));
    }

    std::println("== ejercicio 1: otro actor");
    {
        std::vector<Esfera> e = escena_base(0);
        e.push_back({{0.7, 0.3, 2.8}, 0.3, {0.2, 0.7, 0.3}, 0});
        std::println("píxeles que cambian: {}", distintos(pinta(e, normal), base));
    }

    std::println("== ejercicio 2: sin separar el rayo de sombra");
    {
        Opciones o;
        o.separa_sombra = false;
        const Imagen acne = pinta(escena_base(0), o);
        std::println("píxeles distintos: {} de {}, media {:.1f}", distintos(acne, base), ancho * alto, media(acne));
        umbral = 0;
        const Imagen acne0 = pinta(escena_base(0), o);
        std::println("y con umbral 0: píxeles distintos {}, media {:.1f}", distintos(acne0, base), media(acne0));
        o.separa_sombra = true;
        std::println("umbral 0 separando la sombra: píxeles distintos {}", distintos(pinta(escena_base(0), o), base));
        umbral = 1e-9;
    }

    std::println("== ejercicio 3: dos focos");
    {
        Opciones o;
        o.luces = {{-3, 5, 1}, {3, 4, 0}};
        const Imagen dos = pinta(escena_base(0), o);
        std::println("píxeles distintos: {}, media {:.1f}", distintos(dos, base), media(dos));
    }

    std::println("== ejercicio 4: gamma");
    std::println("media {:.1f} (antes {:.1f})", media(pinta(escena_base(0), normal, 1, true)), media(base));

    std::println("== ejercicio 5: 2 × 2 rayos por píxel");
    std::println("píxeles distintos: {}", distintos(pinta(escena_base(0), normal, 2), base));
}
