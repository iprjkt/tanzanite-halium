#include <stdint.h>

long lround(double x) {
    if (x >= 0.0) {
        double y = x + 0.5;
        return (long)y;
    } else {
        double y = x - 0.5;
        return (long)y;
    }
}

double log10(double x) {
    if (x <= 0.0) {
        union { uint64_t u; double d; } r;
        r.u = (x == 0.0) ? 0xFFF0000000000000ULL : 0x7FF8000000000000ULL;
        return r.d;
    }
    union { double d; uint64_t u; } v;
    v.d = x;
    int exp = (int)((v.u >> 52) & 0x7FF) - 1023;
    v.u = (v.u & 0x000FFFFFFFFFFFFFULL) | 0x3FF0000000000000ULL;
    double m = v.d; /* m in [1, 2) */
    /* ln(m) = 2 * (t + t^3/3 + t^5/5 + ...), t = (m - 1) / (m + 1) in [0, 1/3) */
    double t = (m - 1.0) / (m + 1.0);
    double t2 = t * t;
    double sum = t;
    double term = t;
    for (int k = 3; k <= 21; k += 2) {
        term *= t2;
        sum += term / (double)k;
    }
    double ln_x = 2.0 * sum + (double)exp * 0.693147180559945309417;
    return ln_x * 0.434294481903251827651;
}
