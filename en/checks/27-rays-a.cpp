// Check for chapter 27: the facts in the sections and the exercises.
// Each image is summed up by an FNV-1a fingerprint of its bytes (the same on any machine).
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

double threshold = 1e-9;  // exercise 2: with 0, would the sphere cover itself?

std::optional<double> hit(const Ray& r, const Sphere& e) {
    const Vec3 oc = r.origin - e.center;
    const double b = dot(oc, r.direction);
    const double c = dot(oc, oc) - e.radius * e.radius;
    const double d = b * b - c;
    if (d < 0) {
        return std::nullopt;
    }
    const double t = -b - std::sqrt(d);
    if (t < threshold) {
        return std::nullopt;
    }
    return t;
}

struct Options {
    bool lift_shadow = true;               // exercise 2: without the 1e-6 * n
    std::vector<Vec3> lights{{-3, 5, 1}};  // exercise 3: two spotlights
    int bounces = 0;                       // section 8 and exercise 8
};

Vec3 color(const Ray& r, const std::vector<Sphere>& scene, const Options& o, int bounces, bool* backdrop = nullptr) {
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
        if (backdrop) {
            *backdrop = true;
        }
        return {0.02, 0.02, 0.05};
    }
    const Sphere& e = scene[which];
    const Vec3 p = r.origin + *nearest * r.direction;
    const Vec3 n = unit(p - e.center);
    double total = 0;
    for (const Vec3& light : o.lights) {
        const Vec3 to_light = unit(light - p);
        double brightness = std::max(0.0, dot(n, to_light));
        const Ray shadow{o.lift_shadow ? p + 1e-6 * n : p, to_light};
        const double light_distance = std::sqrt(dot(light - p, light - p));
        for (const Sphere& other : scene) {
            const std::optional<double> t = hit(shadow, other);
            if (t && *t < light_distance) {
                brightness = 0;
            }
        }
        total += brightness / static_cast<double>(o.lights.size());
    }
    const Vec3 own = (0.1 + 0.9 * total) * e.color;
    if (e.mirror == 0 || bounces == 0) {
        return own;
    }
    const Vec3 bounce = r.direction - 2 * dot(r.direction, n) * n;
    const Vec3 reflection = color({p + 1e-6 * n, bounce}, scene, o, bounces - 1);
    return (1 - e.mirror) * own + e.mirror * reflection;
}

int byte(double c) {
    return static_cast<int>(255 * std::clamp(c, 0.0, 1.0));
}

const int width = 640;
const int height = 360;

std::vector<Sphere> base_scene(double mirror) {
    return {
        {{0, -1000, 0}, 1000, {0.6, 0.45, 0.3}, 0},
        {{-1.4, 0.7, 4.2}, 0.7, {0.85, 0.15, 0.2}, 0},
        {{0, 1, 5}, 1, {0.95, 0.85, 0.3}, mirror},
        {{1.3, 0.5, 3.6}, 0.5, {0.2, 0.4, 0.9}, 0},
    };
}

struct Image {
    std::vector<unsigned char> bytes;
    int backdrop_top = 0;
    int backdrop_bottom = 0;
};

// samples: 1 (one ray per pixel) or 2 (2 × 2 rays, exercise 5); gamma: exercise 4.
Image paint(const std::vector<Sphere>& scene, const Options& o, int samples = 1, bool gamma = false, int threads = 1) {
    std::vector<Vec3> px(width * height);
    std::vector<char> is_backdrop(width * height, 0);
    const Vec3 eye{0, 1, 0};
    const auto rows = [&px, &is_backdrop, &scene, &o, samples, eye](int first, int step) {
        for (int row = first; row < height; row += step) {
            for (int col = 0; col < width; col++) {
                Vec3 sum{0, 0, 0};
                bool backdrop = false;
                for (int sy = 0; sy < samples; sy++) {
                    for (int sx = 0; sx < samples; sx++) {
                        const double dx = (sx + 0.5) / samples;
                        const double dy = (sy + 0.5) / samples;
                        const double x = (2 * (col + dx) / width - 1) * width / height;
                        const double y = 1 - 2 * (row + dy) / height;
                        sum = sum + color(Ray{eye, unit({x, y, 1.5})}, scene, o, o.bounces, &backdrop);
                    }
                }
                px[row * width + col] = (1.0 / (samples * samples)) * sum;
                is_backdrop[row * width + col] = backdrop;
            }
        }
    };
    {
        std::vector<std::jthread> h;
        for (int k = 0; k < threads; k++) {
            h.emplace_back([&rows, k, threads] { rows(k, threads); });
        }
    }
    Image im;
    for (std::size_t i = 0; i < px.size(); i++) {
        for (const double c : {px[i].x, px[i].y, px[i].z}) {
            im.bytes.push_back(static_cast<unsigned char>(byte(gamma ? std::sqrt(c) : c)));
        }
        if (is_backdrop[i]) {
            (static_cast<int>(i) / width < height / 2 ? im.backdrop_top : im.backdrop_bottom)++;
        }
    }
    return im;
}

std::uint64_t fingerprint(const std::vector<unsigned char>& b) {
    std::uint64_t h = 14695981039346656037ULL;
    for (const unsigned char c : b) {
        h = (h ^ c) * 1099511628211ULL;
    }
    return h;
}

int distinct(const Image& a, const Image& b) {
    int n = 0;
    for (std::size_t i = 0; i < a.bytes.size(); i += 3) {
        n += a.bytes[i] != b.bytes[i] || a.bytes[i + 1] != b.bytes[i + 1] || a.bytes[i + 2] != b.bytes[i + 2];
    }
    return n;
}

double average(const Image& a) {
    double s = 0;
    for (const unsigned char c : a.bytes) {
        s += c;
    }
    return s / static_cast<double>(a.bytes.size());
}

int main() {
    const Options normal;
    const Image base = paint(base_scene(0), normal);
    std::println("base: fingerprint {:016x}, average {:.1f}", fingerprint(base.bytes), average(base));
    std::println("section 7: background pixels, top {} and bottom {}, out of {} in each half", base.backdrop_top, base.backdrop_bottom, width * height / 2);
    std::println("section 7: with 2 alternating threads, the same: {}; with 4 threads, the same: {}", paint(base_scene(0), normal, 1, false, 2).bytes == base.bytes,
                 paint(base_scene(0), normal, 1, false, 4).bytes == base.bytes);

    std::println("== section 8 and exercise 8: mirrors");
    for (const int bounces : {0, 1, 3, 10}) {
        Options o;
        o.bounces = bounces;
        const Image im = paint(base_scene(0.7), o);
        std::println("bounces {}: fingerprint {:016x}, the same as without mirrors: {}, different from 3 bounces: {}", bounces, fingerprint(im.bytes), im.bytes == base.bytes,
                     distinct(im, paint(base_scene(0.7), [] { Options x; x.bounces = 3; return x; }())));
    }

    std::println("== exercise 1: another actor");
    {
        std::vector<Sphere> e = base_scene(0);
        e.push_back({{0.7, 0.3, 2.8}, 0.3, {0.2, 0.7, 0.3}, 0});
        std::println("pixels that change: {}", distinct(paint(e, normal), base));
    }

    std::println("== exercise 2: without moving the shadow ray away");
    {
        Options o;
        o.lift_shadow = false;
        const Image acne = paint(base_scene(0), o);
        std::println("different pixels: {} out of {}, average {:.1f}", distinct(acne, base), width * height, average(acne));
        threshold = 0;
        const Image acne0 = paint(base_scene(0), o);
        std::println("and with threshold 0: different pixels {}, average {:.1f}", distinct(acne0, base), average(acne0));
        o.lift_shadow = true;
        std::println("threshold 0, moving the shadow away: different pixels {}", distinct(paint(base_scene(0), o), base));
        threshold = 1e-9;
    }

    std::println("== exercise 3: two spotlights");
    {
        Options o;
        o.lights = {{-3, 5, 1}, {3, 4, 0}};
        const Image two = paint(base_scene(0), o);
        std::println("different pixels: {}, average {:.1f}", distinct(two, base), average(two));
    }

    std::println("== exercise 4: gamma");
    std::println("average {:.1f} (before {:.1f})", average(paint(base_scene(0), normal, 1, true)), average(base));

    std::println("== exercise 5: 2 × 2 rays per pixel");
    std::println("different pixels: {}", distinct(paint(base_scene(0), normal, 2), base));
}
