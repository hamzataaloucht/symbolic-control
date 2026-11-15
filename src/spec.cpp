#include "spec.hpp"

const Region REGIONS[5] = {
    {0, 0, 0, 0},
    {4.0, 5.0, 8.5, 9.5},
    {8.5, 9.5, 2.0, 3.0},
    {2.0, 3.0, 0.5, 1.5},
    {3.0, 7.0, 3.0, 7.0},
};

const int DELTA[5][5] = {
    {A, B, C, A, E},
    {B, B, E, D, E},
    {C, E, C, D, E},
    {D, D, D, D, D},
    {E, E, E, E, E},
};

std::vector<int> makeLabels() {
    std::vector<int> labels(CELLS, 0);
    for (int cell = 0; cell < CELLS; cell++) {
        State c = centre(cell);
        for (int k = 1; k <= 4; k++) {
            const Region& r = REGIONS[k];
            if (c.x1 >= r.x1min && c.x1 <= r.x1max && c.x2 >= r.x2min && c.x2 <= r.x2max) {
                labels[cell] = k;
            }
        }
    }
    return labels;
}

int newMemory(int mem, int cell, const std::vector<int>& labels) {
    if (cell == OUT) return E;
    return DELTA[mem][labels[cell]];
}
