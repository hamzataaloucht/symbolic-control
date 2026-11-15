#pragma once
#include <vector>
#include "common.hpp"

struct SuccBox {
    int lo1, hi1;
    int lo2, hi2;
    int lo3, n3;
    bool out;
};

struct Abstraction {
    std::vector<SuccBox> box;
};

Abstraction buildAbstraction();
