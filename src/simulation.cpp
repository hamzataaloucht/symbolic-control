#include <fstream>
#include "simulation.hpp"

std::vector<Step> simulate(State start, const CheatSheet& sheet, const std::vector<int>& labels,
                           std::mt19937& rng, int maxSteps) {
    std::uniform_real_distribution<double> wind(-0.05, 0.05);
    std::vector<Step> run;

    State x = start;
    int cell = q(x);
    int mem = newMemory(A, cell, labels);

    for (int t = 0; t <= maxSteps; t++) {
        Step step;
        step.x = x;
        step.cell = cell;
        step.mem = mem;
        step.move = -1;

        if (mem == D || mem == E || cell == OUT) {
            run.push_back(step);
            break;
        }
        int m = sheet.move[mem * CELLS + cell];
        step.move = m;
        run.push_back(step);
        if (m == -1) break;

        State w = {wind(rng), wind(rng), wind(rng)};
        x = f(x, p(m), w);
        cell = q(x);
        mem = newMemory(mem, cell, labels);
    }
    return run;
}

bool success(const std::vector<Step>& run) {
    return run.back().mem == D;
}

void saveCsv(const std::vector<Step>& run, const std::string& filename) {
    std::ofstream file(filename);
    file << "t,x1,x2,x3,cell,mem,move\n";
    for (int t = 0; t < (int)run.size(); t++) {
        const Step& s = run[t];
        file << t << "," << s.x.x1 << "," << s.x.x2 << "," << s.x.x3 << ","
             << s.cell << "," << s.mem << "," << s.move << "\n";
    }
}
