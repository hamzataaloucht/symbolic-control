#pragma once
#include <vector>
#include "common.hpp"
#include "spec.hpp"
#include "abstraction.hpp"

struct CheatSheet {
    std::vector<int> number;
    std::vector<int> move;
    int rounds = 0;
};

CheatSheet synthesize(const Abstraction& abs, const std::vector<int>& labels);
bool canWin(const CheatSheet& sheet, int mem, int cell);
double winningStartPercent(const CheatSheet& sheet, const std::vector<int>& labels);
