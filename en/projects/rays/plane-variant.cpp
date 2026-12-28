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

double dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unit(Vec3 a) {
    return (1 / std::sqrt(dot(a, a))) * a;
}

struct Ray {
    Vec3 origin;
    Vec3 direction;
};

struct Sphere {
    Vec3 center;
    double radius;
    Vec3 color;
};

struct Plane {
    double level;
    Vec3 color;
};

using Shape = std::variant<Sphere, Plane>;

std::optional<double> hit(const Ray& r, const Sphere& e) {
    const Vec3 oc = r.origin - e.center;
    const double b = dot(oc, r.direction);
    const double c = dot(oc, oc) - e.radius * e.radius;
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

std::optional<double> hit(const Ray& r, const Plane& s) {
    if (r.direction.y >= 0) {
        return std::nullopt;
    }
    const double t = (s.level - r.origin.y) / r.direction.y;
    if (t < 1e-9) {
        return std::nullopt;
    }
    return t;
}

Vec3 normal(Vec3 p, const Sphere& e) {
    return unit(p - e.center);
}

Vec3 normal(Vec3, const Plane&) {
    return {0, 1, 0};
}

Vec3 color(const Ray& r, const std::vector<Shape>& scene, Vec3 light) {
    std::optional<double> nearest;
    std::size_t which = 0;
    for (std::size_t i = 0; i < scene.size(); i++) {
        const std::optional<double> t = std::visit([&r](const auto& f) { return hit(r, f); }, scene[i]);
        if (t && (!nearest || *t < *nearest)) {
            nearest = t;
            which = i;
        }
    }
    if (!nearest) {
        return {0.02, 0.02, 0.05};
    }
    const Vec3 p = r.origin + *nearest * r.direction;
    const Vec3 n = std::visit([p](const auto& f) { return normal(p, f); }, scene[which]);
    const Vec3 to_light = unit(light - p);
    double brightness = std::max(0.0, dot(n, to_light));
    const Ray shadow{p + 1e-6 * n, to_light};
    const double light_distance = std::sqrt(dot(light - p, light - p));
    for (const auto& other : scene) {
        const std::optional<double> t = std::visit([&shadow](const auto& f) { return hit(shadow, f); }, other);
        if (t && *t < light_distance) {
            brightness = 0;
        }
    }
    return (0.1 + 0.9 * brightness) * std::visit([](const auto& f) { return f.color; }, scene[which]);
}

int byte(double c) {
    return static_cast<int>(255 * std::clamp(c, 0.0, 1.0));
}

int main() {
    const int width = 640;
    const int height = 360;
    const std::vector<Shape> scene = {
        Plane{0, {0.6, 0.45, 0.3}},
        Sphere{{-1.4, 0.7, 4.2}, 0.7, {0.85, 0.15, 0.2}},
        Sphere{{0, 1, 5}, 1, {0.95, 0.85, 0.3}},
        Sphere{{1.3, 0.5, 3.6}, 0.5, {0.2, 0.4, 0.9}},
    };
    const Vec3 eye{0, 1, 0};
    const Vec3 light{-3, 5, 1};
    std::vector<Vec3> image(width * height);
    const auto paint = [&image, &scene, eye, light, width, height] {
        for (int row = 0; row < height; row++) {
            for (int col = 0; col < width; col++) {
                const double x = (2 * (col + 0.5) / width - 1) * width / height;
                const double y = 1 - 2 * (row + 0.5) / height;
                image[row * width + col] = color(Ray{eye, unit({x, y, 1.5})}, scene, light);
            }
        }
    };
    paint();
    std::println("P3\n{} {}\n255", width, height);
    for (const Vec3& c : image) {
        std::println("{} {} {}", byte(c.x), byte(c.y), byte(c.z));
    }
}
