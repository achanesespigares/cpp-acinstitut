#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <print>
#include <vector>
#include <memory>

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

class Figura {
public:
    virtual ~Figura() = default;
    virtual std::optional<double> choca(const Rayo& r) const = 0;
    virtual Vec3 normal(Vec3 p) const = 0;
    virtual Vec3 color() const = 0;
};

class Esfera : public Figura {
public:
    Esfera(Vec3 centro, double radio, Vec3 color) : centro_{centro}, radio_{radio}, color_{color} {}
    std::optional<double> choca(const Rayo& r) const override {
        const Vec3 oc = r.origen - centro_;
        const double b = punto(oc, r.direccion);
        const double c = punto(oc, oc) - radio_ * radio_;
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
    Vec3 normal(Vec3 p) const override {
        return unitario(p - centro_);
    }
    Vec3 color() const override {
        return color_;
    }

private:
    Vec3 centro_;
    double radio_;
    Vec3 color_;
};

class Plano : public Figura {
public:
    Plano(double altura, Vec3 color) : altura_{altura}, color_{color} {}
    std::optional<double> choca(const Rayo& r) const override {
        if (r.direccion.y >= 0) {
            return std::nullopt;
        }
        const double t = (altura_ - r.origen.y) / r.direccion.y;
        if (t < 1e-9) {
            return std::nullopt;
        }
        return t;
    }
    Vec3 normal(Vec3) const override {
        return {0, 1, 0};
    }
    Vec3 color() const override {
        return color_;
    }

private:
    double altura_;
    Vec3 color_;
};

Vec3 color(const Rayo& r, const std::vector<std::unique_ptr<Figura>>& escena, Vec3 luz) {
    std::optional<double> cerca;
    std::size_t cual = 0;
    for (std::size_t i = 0; i < escena.size(); i++) {
        const std::optional<double> t = escena[i]->choca(r);
        if (t && (!cerca || *t < *cerca)) {
            cerca = t;
            cual = i;
        }
    }
    if (!cerca) {
        return {0.02, 0.02, 0.05};
    }
    const Vec3 p = r.origen + *cerca * r.direccion;
    const Vec3 n = escena[cual]->normal(p);
    const Vec3 hacia_luz = unitario(luz - p);
    double brillo = std::max(0.0, punto(n, hacia_luz));
    const Rayo sombra{p + 1e-6 * n, hacia_luz};
    const double hasta_luz = std::sqrt(punto(luz - p, luz - p));
    for (const auto& otra : escena) {
        const std::optional<double> t = otra->choca(sombra);
        if (t && *t < hasta_luz) {
            brillo = 0;
        }
    }
    return (0.1 + 0.9 * brillo) * escena[cual]->color();
}

int byte(double c) {
    return static_cast<int>(255 * std::clamp(c, 0.0, 1.0));
}

int main() {
    const int ancho = 640;
    const int alto = 360;
    std::vector<std::unique_ptr<Figura>> escena;
    escena.push_back(std::make_unique<Plano>(0, Vec3{0.6, 0.45, 0.3}));
    escena.push_back(std::make_unique<Esfera>(Vec3{-1.4, 0.7, 4.2}, 0.7, Vec3{0.85, 0.15, 0.2}));
    escena.push_back(std::make_unique<Esfera>(Vec3{0, 1, 5}, 1, Vec3{0.95, 0.85, 0.3}));
    escena.push_back(std::make_unique<Esfera>(Vec3{1.3, 0.5, 3.6}, 0.5, Vec3{0.2, 0.4, 0.9}));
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
