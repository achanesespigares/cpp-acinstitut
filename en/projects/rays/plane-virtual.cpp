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

class Shape {
public:
    virtual ~Shape() = default;
    virtual std::optional<double> hit(const Ray& r) const = 0;
    virtual Vec3 normal(Vec3 p) const = 0;
    virtual Vec3 color() const = 0;
};

class Sphere : public Shape {
public:
    Sphere(Vec3 center, double radius, Vec3 color) : center_{center}, radius_{radius}, color_{color} {}
    std::optional<double> hit(const Ray& r) const override {
        const Vec3 oc = r.origin - center_;
        const double b = dot(oc, r.direction);
        const double c = dot(oc, oc) - radius_ * radius_;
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
        return unit(p - center_);
    }
    Vec3 color() const override {
        return color_;
    }

private:
    Vec3 center_;
    double radius_;
    Vec3 color_;
};

class Plane : public Shape {
public:
    Plane(double level, Vec3 color) : level_{level}, color_{color} {}
    std::optional<double> hit(const Ray& r) const override {
        if (r.direction.y >= 0) {
            return std::nullopt;
        }
        const double t = (level_ - r.origin.y) / r.direction.y;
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
    double level_;
    Vec3 color_;
};

Vec3 color(const Ray& r, const std::vector<std::unique_ptr<Shape>>& scene, Vec3 light) {
    std::optional<double> nearest;
    std::size_t which = 0;
    for (std::size_t i = 0; i < scene.size(); i++) {
        const std::optional<double> t = scene[i]->hit(r);
        if (t && (!nearest || *t < *nearest)) {
            nearest = t;
            which = i;
        }
    }
    if (!nearest) {
        return {0.02, 0.02, 0.05};
    }
    const Vec3 p = r.origin + *nearest * r.direction;
    const Vec3 n = scene[which]->normal(p);
    const Vec3 to_light = unit(light - p);
    double brightness = std::max(0.0, dot(n, to_light));
    const Ray shadow{p + 1e-6 * n, to_light};
    const double light_distance = std::sqrt(dot(light - p, light - p));
    for (const auto& other : scene) {
        const std::optional<double> t = other->hit(shadow);
        if (t && *t < light_distance) {
            brightness = 0;
        }
    }
    return (0.1 + 0.9 * brightness) * scene[which]->color();
}

int byte(double c) {
    return static_cast<int>(255 * std::clamp(c, 0.0, 1.0));
}

int main() {
    const int width = 640;
    const int height = 360;
    std::vector<std::unique_ptr<Shape>> scene;
    scene.push_back(std::make_unique<Plane>(0, Vec3{0.6, 0.45, 0.3}));
    scene.push_back(std::make_unique<Sphere>(Vec3{-1.4, 0.7, 4.2}, 0.7, Vec3{0.85, 0.15, 0.2}));
    scene.push_back(std::make_unique<Sphere>(Vec3{0, 1, 5}, 1, Vec3{0.95, 0.85, 0.3}));
    scene.push_back(std::make_unique<Sphere>(Vec3{1.3, 0.5, 3.6}, 0.5, Vec3{0.2, 0.4, 0.9}));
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
