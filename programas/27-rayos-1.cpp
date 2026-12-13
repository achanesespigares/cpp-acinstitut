#include <cmath>
#include <optional>
#include <print>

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

int main() {
    const Esfera amarilla{{0, 1, 5}, 1, {0.95, 0.85, 0.3}};
    const Vec3 ojo{0, 1, 0};
    const Rayo recto{ojo, {0, 0, 1}};
    const Rayo arriba{ojo, unitario({0, 0.5, 1})};
    const std::optional<double> t1 = choca(recto, amarilla);
    const std::optional<double> t2 = choca(arriba, amarilla);
    std::println("{} {}", t1.value_or(-1), t2.value_or(-1));
}
