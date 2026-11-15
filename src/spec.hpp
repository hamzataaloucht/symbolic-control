#pragma once
#include <vector>
#include "common.hpp"

const int A = 0;
const int B = 1;
const int C = 2;
const int D = 3;
const int E = 4;

struct Region {
    double x1min, x1max, x2min, x2max;
};

extern const Region REGIONS[5];
extern const int DELTA[5][5];

std::vector<int> makeLabels();
int newMemory(int mem, int cell, const std::vector<int>& labels);
