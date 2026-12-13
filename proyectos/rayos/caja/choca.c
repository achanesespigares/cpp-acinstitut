#include <math.h>
#include <stdbool.h>
#include <stdio.h>

struct vec3 { double x, y, z; };

struct vec3 resta(struct vec3 a, struct vec3 b) {
    return (struct vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}
double punto(struct vec3 a, struct vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

bool choca(struct vec3 o, struct vec3 d, struct vec3 c, double r, double *t) {
    struct vec3 oc = resta(o, c);
    double b = punto(oc, d);
    double disc = b * b - (punto(oc, oc) - r * r);
    if (disc < 0) return false;
    *t = -b - sqrt(disc);
    return *t >= 1e-9;
}

int main(void) {
    double t;
    bool si = choca((struct vec3){0, 1, 0}, (struct vec3){0, 0, 1}, (struct vec3){0, 1, 5}, 1, &t);
    printf("%d %g\n", si, t);
}
