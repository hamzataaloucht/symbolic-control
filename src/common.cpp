#include <cmath>
#include "common.hpp"

double wrap(double angle) {
    double a = std::fmod(angle + PI, 2 * PI);
    if (a < 0) a = a + 2 * PI;
    return a - PI;
}

State f(State x, Input u, State w) {
    State next;
    next.x1 = x.x1 + u.u1 * std::cos(x.x3) + w.x1;
    next.x2 = x.x2 + u.u1 * std::sin(x.x3) + w.x2;
    next.x3 = wrap(x.x3 + u.u2 + w.x3);
    return next;
}

int q(State x) {
    if (x.x1 < 0 || x.x1 > 10 || x.x2 < 0 || x.x2 > 10) return OUT;
    int i1 = (int)std::floor(x.x1 / H1);
    int i2 = (int)std::floor(x.x2 / H2);
    int i3 = (int)std::floor((wrap(x.x3) + PI) / H3);
    if (i1 > N1 - 1) i1 = N1 - 1;
    if (i2 > N2 - 1) i2 = N2 - 1;
    if (i3 > N3 - 1) i3 = N3 - 1;
    return (i1 * N2 + i2) * N3 + i3;
}

Input p(int m) {
    double speeds[3] = {0.25, 0.625, 1.0};
    double turns[5] = {-1.0, -0.5, 0.0, 0.5, 1.0};
    Input u;
    u.u1 = speeds[m / 5];
    u.u2 = turns[m % 5];
    return u;
}

State centre(int cell) {
    int i1 = cell / (N2 * N3);
    int i2 = (cell / N3) % N2;
    int i3 = cell % N3;
    State c;
    c.x1 = (i1 + 0.5) * H1;
    c.x2 = (i2 + 0.5) * H2;
    c.x3 = -PI + (i3 + 0.5) * H3;
    return c;
}
