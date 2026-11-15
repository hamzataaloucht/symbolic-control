#include <cmath>
#include "abstraction.hpp"

SuccBox makeBox(State c, Input u) {
    SuccBox b;
    double y1 = c.x1 + u.u1 * std::cos(c.x3);
    double y2 = c.x2 + u.u1 * std::sin(c.x3);
    double y3 = c.x3 + u.u2;

    double r = 0.05 + 0.105 * u.u1 + 0.05;
    double r3 = 0.105 + 0.05;

    b.out = (y1 - r < 0 || y1 + r > 10 || y2 - r < 0 || y2 + r > 10);
    if (b.out) {
        b.lo1 = b.hi1 = b.lo2 = b.hi2 = b.lo3 = b.n3 = 0;
        return b;
    }

    b.lo1 = (int)std::floor((y1 - r) / H1);
    b.hi1 = (int)std::floor((y1 + r) / H1);
    b.lo2 = (int)std::floor((y2 - r) / H2);
    b.hi2 = (int)std::floor((y2 + r) / H2);
    if (b.hi1 > N1 - 1) b.hi1 = N1 - 1;
    if (b.hi2 > N2 - 1) b.hi2 = N2 - 1;

    int klo = (int)std::floor((y3 - r3 + PI) / H3);
    int khi = (int)std::floor((y3 + r3 + PI) / H3);
    b.lo3 = ((klo % N3) + N3) % N3;
    b.n3 = khi - klo + 1;
    if (b.n3 > N3) b.n3 = N3;
    return b;
}

Abstraction buildAbstraction() {
    Abstraction abs;
    abs.box.resize(CELLS * MOVES);
    for (int cell = 0; cell < CELLS; cell++) {
        for (int m = 0; m < MOVES; m++) {
            abs.box[cell * MOVES + m] = makeBox(centre(cell), p(m));
        }
    }
    return abs;
}
