#include <math.h>
#include <stdbool.h>
#include <stdio.h>

struct vec3 { double x, y, z; };

struct vec3 subtract(struct vec3 a, struct vec3 b) {
    return (struct vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}
double dot(struct vec3 a, struct vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

bool hit(struct vec3 o, struct vec3 d, struct vec3 c, double r, double *t) {
    struct vec3 oc = subtract(o, c);
    double b = dot(oc, d);
    double disc = b * b - (dot(oc, oc) - r * r);
    if (disc < 0) return false;
    *t = -b - sqrt(disc);
    return *t >= 1e-9;
}

int main(void) {
    double t;
    bool yes = hit((struct vec3){0, 1, 0}, (struct vec3){0, 0, 1}, (struct vec3){0, 1, 5}, 1, &t);
    printf("%d %g\n", yes, t);
}
