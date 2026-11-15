#pragma once
#include <random>
#include <string>
#include <vector>
#include "common.hpp"
#include "spec.hpp"
#include "synthesis.hpp"

struct Step {
    State x;
    int cell;
    int mem;
    int move;
};

std::vector<Step> simulate(State start, const CheatSheet& sheet, const std::vector<int>& labels,
                           std::mt19937& rng, int maxSteps = 200);
bool success(const std::vector<Step>& run);
void saveCsv(const std::vector<Step>& run, const std::string& filename);
