#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <print>
#include <vector>
#include <variant>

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

struct Plano {
    double altura;
    Vec3 color;
};

using Figura = std::variant<Esfera, Plano>;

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

std::optional<double> choca(const Rayo& r, const Plano& s) {
    if (r.direccion.y >= 0) {
        return std::nullopt;
    }
    const double t = (s.altura - r.origen.y) / r.direccion.y;
    if (t < 1e-9) {
        return std::nullopt;
    }
    return t;
}

Vec3 normal(Vec3 p, const Esfera& e) {
    return unitario(p - e.centro);
}

Vec3 normal(Vec3, const Plano&) {
    return {0, 1, 0};
}

Vec3 color(const Rayo& r, const std::vector<Figura>& escena, Vec3 luz) {
    std::optional<double> cerca;
    std::size_t cual = 0;
    for (std::size_t i = 0; i < escena.size(); i++) {
        const std::optional<double> t = std::visit([&r](const auto& f) { return choca(r, f); }, escena[i]);
        if (t && (!cerca || *t < *cerca)) {
            cerca = t;
            cual = i;
        }
    }
    if (!cerca) {
        return {0.02, 0.02, 0.05};
    }
    const Vec3 p = r.origen + *cerca * r.direccion;
    const Vec3 n = std::visit([p](const auto& f) { return normal(p, f); }, escena[cual]);
    const Vec3 hacia_luz = unitario(luz - p);
    double brillo = std::max(0.0, punto(n, hacia_luz));
    const Rayo sombra{p + 1e-6 * n, hacia_luz};
    const double hasta_luz = std::sqrt(punto(luz - p, luz - p));
    for (const auto& otra : escena) {
        const std::optional<double> t = std::visit([&sombra](const auto& f) { return choca(sombra, f); }, otra);
        if (t && *t < hasta_luz) {
            brillo = 0;
        }
    }
    return (0.1 + 0.9 * brillo) * std::visit([](const auto& f) { return f.color; }, escena[cual]);
}

int byte(double c) {
    return static_cast<int>(255 * std::clamp(c, 0.0, 1.0));
}

int main() {
    const int ancho = 640;
    const int alto = 360;
    const std::vector<Figura> escena = {
        Plano{0, {0.6, 0.45, 0.3}},
        Esfera{{-1.4, 0.7, 4.2}, 0.7, {0.85, 0.15, 0.2}},
        Esfera{{0, 1, 5}, 1, {0.95, 0.85, 0.3}},
        Esfera{{1.3, 0.5, 3.6}, 0.5, {0.2, 0.4, 0.9}},
    };
    const Vec3 ojo{0, 1, 0};
    const Vec3 luz{-3, 5, 1};
    std::vector<Vec3> imagen(ancho * alto);
    const auto pinta = [&imagen, &escena, ojo, luz, ancho, alto] {
        for (int fila = 0; fila < alto; fila++) {
            for (int col = 0; col < ancho; col++) {
                const double x = (2 * (col + 0.5) / ancho - 1) * ancho / alto;
                const double y = 1 - 2 * (fila + 0.5) / alto;
                imagen[fila * ancho + col] = color(Rayo{ojo, unitario({x, y, 1.5})}, escena, luz);
            }
        }
    };
    pinta();
    std::println("P3\n{} {}\n255", ancho, alto);
    for (const Vec3& c : imagen) {
        std::println("{} {} {}", byte(c.x), byte(c.y), byte(c.z));
    }
}
