#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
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
};

std::optional<double> choca(const Rayo& r, const Esfera& e) {
    const Vec3 oc = r.origen - e.centro;
    const double b = punto(oc, r.direccion);
    const double c = punto(oc, oc) - e.radio * e.radio;
    const double d = b * b - c;
    if (d < 0) {
        return std::nullopt;
    }
    const double t = -b - std::sqrt(d);
    if (t < 1e-9) {
        return std::nullopt;
    }
    return t;
}

Vec3 color(const Rayo& r, const std::vector<Esfera>& escena, Vec3 luz) {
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
        return {0.02, 0.02, 0.05};
    }
    const Esfera& e = escena[cual];
    const Vec3 p = r.origen + *cerca * r.direccion;
    const Vec3 n = unitario(p - e.centro);
    const Vec3 hacia_luz = unitario(luz - p);
    double brillo = std::max(0.0, punto(n, hacia_luz));
    const Rayo sombra{p + 1e-6 * n, hacia_luz};
    const double hasta_luz = std::sqrt(punto(luz - p, luz - p));
    for (const Esfera& otra : escena) {
        const std::optional<double> t = choca(sombra, otra);
        if (t && *t < hasta_luz) {
            brillo = 0;
        }
    }
    return (0.1 + 0.9 * brillo) * e.color;
}

int byte(double c) {
    return static_cast<int>(255 * std::clamp(c, 0.0, 1.0));
}

const int ancho = 640;
const int alto = 360;
const std::vector<Esfera> escena = {
    {{0, -1000, 0}, 1000, {0.6, 0.45, 0.3}},
    {{-1.4, 0.7, 4.2}, 0.7, {0.85, 0.15, 0.2}},
    {{0, 1, 5}, 1, {0.95, 0.85, 0.3}},
    {{1.3, 0.5, 3.6}, 0.5, {0.2, 0.4, 0.9}},
};
const Vec3 ojo{0, 1, 0};
const Vec3 luz{-3, 5, 1};

void pinta(std::vector<Vec3>& imagen, int primera, int salto) {
    for (int fila = primera; fila < alto; fila += salto) {
        for (int col = 0; col < ancho; col++) {
            const double x = (2 * (col + 0.5) / ancho - 1) * ancho / alto;
            const double y = 1 - 2 * (fila + 0.5) / alto;
            const Rayo r{ojo, unitario({x, y, 1.5})};
            imagen[fila * ancho + col] = color(r, escena, luz);
        }
    }
}

int main() {
    std::vector<Vec3> imagen(ancho * alto);
    {
        std::jthread a{[&imagen] { pinta(imagen, 0, 2); }};
        std::jthread b{[&imagen] { pinta(imagen, 1, 2); }};
    }
    std::vector<unsigned char> bytes;
    bytes.reserve(imagen.size() * 3);
    for (const Vec3& c : imagen) {
        bytes.push_back(static_cast<unsigned char>(byte(c.x)));
        bytes.push_back(static_cast<unsigned char>(byte(c.y)));
        bytes.push_back(static_cast<unsigned char>(byte(c.z)));
    }
    std::print("P6\n{} {}\n255\n", ancho, alto);
    std::fflush(stdout);
    std::fwrite(bytes.data(), 1, bytes.size(), stdout);
}
