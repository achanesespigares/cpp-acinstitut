#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <print>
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
    double mirror;
};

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

Vec3 color(const Ray& r, const std::vector<Sphere>& scene, Vec3 light, int bounces) {
    std::optional<double> nearest;
    std::size_t which = 0;
    for (std::size_t i = 0; i < scene.size(); i++) {
        const std::optional<double> t = hit(r, scene[i]);
        if (t && (!nearest || *t < *nearest)) {
            nearest = t;
            which = i;
        }
    }
    if (!nearest) {
        return {0.02, 0.02, 0.05};
    }
    const Sphere& e = scene[which];
    const Vec3 p = r.origin + *nearest * r.direction;
    const Vec3 n = unit(p - e.center);
    const Vec3 to_light = unit(light - p);
    double brightness = std::max(0.0, dot(n, to_light));
    const Ray shadow{p + 1e-6 * n, to_light};
    const double light_distance = std::sqrt(dot(light - p, light - p));
    for (const Sphere& other : scene) {
        const std::optional<double> t = hit(shadow, other);
        if (t && *t < light_distance) {
            brightness = 0;
        }
    }
    const Vec3 own = (0.1 + 0.9 * brightness) * e.color;
    if (e.mirror == 0 || bounces == 0) {
        return own;
    }
    const Vec3 bounce = r.direction - 2 * dot(r.direction, n) * n;
    const Vec3 reflection = color({p + 1e-6 * n, bounce}, scene, light, bounces - 1);
    return (1 - e.mirror) * own + e.mirror * reflection;
}

int byte(double c) {
    return static_cast<int>(255 * std::clamp(c, 0.0, 1.0));
}

int main() {
    const int width = 640;
    const int height = 360;
    const std::vector<Sphere> scene = {
        {{0, -1000, 0}, 1000, {0.6, 0.45, 0.3}, 0},
        {{-1.4, 0.7, 4.2}, 0.7, {0.85, 0.15, 0.2}, 0},
        {{0, 1, 5}, 1, {0.95, 0.85, 0.3}, 0.7},
        {{1.3, 0.5, 3.6}, 0.5, {0.2, 0.4, 0.9}, 0},
    };
    const Vec3 eye{0, 1, 0};
    const Vec3 light{-3, 5, 1};
    std::println("P3\n{} {}\n255", width, height);
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            const double x = (2 * (col + 0.5) / width - 1) * width / height;
            const double y = 1 - 2 * (row + 0.5) / height;
            const Ray r{eye, unit({x, y, 1.5})};
            const Vec3 c = color(r, scene, light, 3);
            std::println("{} {} {}", byte(c.x), byte(c.y), byte(c.z));
        }
    }
}
