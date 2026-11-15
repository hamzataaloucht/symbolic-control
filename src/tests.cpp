#include <cmath>
#include <iostream>
#include <random>
#include "common.hpp"
#include "spec.hpp"
#include "abstraction.hpp"
#include "synthesis.hpp"
#include "simulation.hpp"

int failures = 0;

void check(bool ok, const std::string& what) {
    std::cout << (ok ? "  [ok]   " : "  [FAIL] ") << what << "\n";
    if (!ok) failures++;
}

int runWord(std::vector<int> word) {
    int mem = A;
    for (int label : word) mem = DELTA[mem][label];
    return mem;
}

void testCommon() {
    std::cout << "common\n";
    State x = f({1, 1, 0}, {0.25, 0}, {0, 0, 0});
    check(std::abs(x.x1 - 1.25) < 1e-12 && std::abs(x.x2 - 1.0) < 1e-12, "f moves straight ahead");
    check(q({10.0, 10.0, PI}) == 299970, "q at the top corner");
    check(q({10.01, 1.0, 0.0}) == OUT, "q outside the map");
    check(p(14).u1 == 1.0 && p(14).u2 == 1.0, "p(14) = (1, 1)");
    check(q(centre(123456)) == 123456, "centre is inside its own cell");
}

void testSpec() {
    std::cout << "spec\n";
    check(runWord({0, 1, 0, 3}) == D, "R1 then R3 -> done");
    check(runWord({1, 2}) == E, "R1 then R2 -> failed");
    check(runWord({4}) == E, "obstacle -> failed");
    check(runWord({3, 1, 3}) == D, "R3 too early is ignored");
    std::vector<int> labels = makeLabels();
    int count[5] = {0, 0, 0, 0, 0};
    for (int l : labels) count[l]++;
    check(count[1] == 3000 && count[2] == 3000 && count[3] == 3000, "R1, R2, R3 have 3000 cells each");
    check(count[4] == 48000, "R4 has 48000 cells");
}

void testAbstraction() {
    std::cout << "abstraction\n";
    Abstraction abs = buildAbstraction();
    std::mt19937 rng(1);
    std::uniform_int_distribution<int> randomCell(0, CELLS - 1);
    std::uniform_int_distribution<int> randomMove(0, MOVES - 1);
    std::uniform_real_distribution<double> u01(0, 1), wind(-0.05, 0.05);
    int bad = 0;
    for (int trial = 0; trial < 20000; trial++) {
        int cell = randomCell(rng), m = randomMove(rng);
        const SuccBox& b = abs.box[cell * MOVES + m];
        State c = centre(cell);
        State x = {c.x1 + (u01(rng) - 0.5) * H1, c.x2 + (u01(rng) - 0.5) * H2, c.x3 + (u01(rng) - 0.5) * H3};
        int next = q(f(x, p(m), {wind(rng), wind(rng), wind(rng)}));
        if (b.out) continue;
        if (next == OUT) { bad++; continue; }
        int i1 = next / (N2 * N3), i2 = (next / N3) % N2, i3 = next % N3;
        bool inside = i1 >= b.lo1 && i1 <= b.hi1 && i2 >= b.lo2 && i2 <= b.hi2 && ((i3 - b.lo3 + N3) % N3) < b.n3;
        if (!inside) bad++;
    }
    check(bad == 0, "20000 random steps all land inside their box");
}

void testSynthesis() {
    std::cout << "synthesis (corridor: [R3] [ ] [ ] [R1], move 0 = left, 1 = right)\n";
    Abstraction abs;
    abs.box.resize(CELLS * MOVES);
    for (SuccBox& b : abs.box) b.out = true;
    auto corridorCell = [](int i) { return (i * N2 + 50) * N3; };
    for (int i = 0; i < 4; i++) {
        for (int m = 0; m <= 1; m++) {
            int next = (m == 0) ? i - 1 : i + 1;
            if (next < 0 || next > 3) continue;
            SuccBox& b = abs.box[corridorCell(i) * MOVES + m];
            b = {next, next, 50, 50, 0, 1, false};
        }
    }
    std::vector<int> labels(CELLS, 0);
    labels[corridorCell(0)] = 3;
    labels[corridorCell(3)] = 1;
    CheatSheet sheet = synthesize(abs, labels);
    auto box = [&](int mem, int i) { return mem * CELLS + corridorCell(i); };
    check(sheet.move[box(B, 2)] == 0 && sheet.number[box(B, 2)] == 2, "(2, sticker): left, 2 steps");
    check(sheet.move[box(A, 2)] == 1 && sheet.number[box(A, 2)] == 4, "(2, no sticker): right, 4 steps");
    check(sheet.rounds == 6, "6 rounds");
}

void testSimulation() {
    std::cout << "simulation\n";
    CheatSheet sheet;
    sheet.move.assign(MEMS * CELLS, 12);
    std::vector<int> labels(CELLS, 0);
    std::mt19937 rng(42);
    std::vector<Step> run = simulate({1, 1, 0}, sheet, labels, rng, 3);
    check(run.size() == 4, "3 steps with a dummy controller");
    check(run.back().x.x1 > 3.5, "robot moved forward");
}

int main() {
    testCommon();
    testSpec();
    testAbstraction();
    testSynthesis();
    testSimulation();
    std::cout << (failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
    return failures;
}
