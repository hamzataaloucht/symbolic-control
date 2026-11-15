#include <chrono>
#include <filesystem>
#include <iostream>
#include <random>
#include "common.hpp"
#include "spec.hpp"
#include "abstraction.hpp"
#include "synthesis.hpp"
#include "simulation.hpp"

double secondsSince(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

int main() {
    std::filesystem::create_directories("output");

    // 1. Specification (Amine)
    std::vector<int> labels = makeLabels();

    // 2. Abstraction (Yahya)
    auto t0 = std::chrono::steady_clock::now();
    Abstraction abs = buildAbstraction();
    std::cout << "Abstraction: " << CELLS << " cells x " << MOVES << " moves in "
              << secondsSince(t0) << " s\n";

    // 3. Synthesis (Hamza)
    auto t1 = std::chrono::steady_clock::now();
    std::cout << "Synthesis:\n";
    CheatSheet sheet = synthesize(abs, labels);
    std::cout << "Synthesis: " << sheet.rounds << " rounds in " << secondsSince(t1) << " s\n";
    std::cout << "Winning start cells: " << winningStartPercent(sheet, labels) << " %\n";

    // 4. Simulation (Oussama)
    State starts[2] = {{0.5, 4.5, 0.0}, {0.5, 4.0, 0.0}};
    for (int k = 0; k < 2; k++) {
        std::mt19937 rng(2026 + k);
        std::vector<Step> run = simulate(starts[k], sheet, labels, rng);
        saveCsv(run, "output/figure6_run" + std::to_string(k) + ".csv");
        std::cout << "Figure 6, run " << k << ": " << (success(run) ? "success" : "FAIL")
                  << " in " << run.size() - 1 << " steps\n";
    }

    int ok = 0;
    for (int k = 0; k < 50; k++) {
        std::mt19937 rng(2026 + k);
        std::vector<Step> run = simulate({6.8, 9.0, 0.0}, sheet, labels, rng);
        saveCsv(run, "output/figure7_run" + std::to_string(k) + ".csv");
        if (success(run)) ok++;
    }
    std::cout << "Figure 7: " << ok << " / 50 runs succeeded\n";

    std::mt19937 rng(7);
    std::uniform_int_distribution<int> randomCell(0, CELLS - 1);
    std::uniform_real_distribution<double> insideCell(-0.5, 0.5);
    int tried = 0;
    ok = 0;
    while (tried < 1000) {
        int cell = randomCell(rng);
        if (!canWin(sheet, newMemory(A, cell, labels), cell)) continue;
        State c = centre(cell);
        State start = {c.x1 + insideCell(rng) * H1, c.x2 + insideCell(rng) * H2, c.x3 + insideCell(rng) * H3};
        if (success(simulate(start, sheet, labels, rng))) ok++;
        tried++;
    }
    std::cout << "Monte Carlo: " << ok << " / 1000 random winning starts succeeded\n";
    return 0;
}
