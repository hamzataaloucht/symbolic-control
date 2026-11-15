#include <iostream>
#include "synthesis.hpp"

bool goodMove(int mem, int cell, int m, const Abstraction& abs,
              const std::vector<int>& labels, const std::vector<int>& number) {
    const SuccBox& landing = abs.box[cell * MOVES + m];
    if (landing.out) return false;

    for (int i1 = landing.lo1; i1 <= landing.hi1; i1++) {
        for (int i2 = landing.lo2; i2 <= landing.hi2; i2++) {
            for (int k = 0; k < landing.n3; k++) {
                int i3 = (landing.lo3 + k) % N3;
                int nextCell = (i1 * N2 + i2) * N3 + i3;
                int nextMem = newMemory(mem, nextCell, labels);
                int nextBox = nextMem * CELLS + nextCell;
                if (number[nextBox] == -1) return false;
            }
        }
    }
    return true;
}

CheatSheet synthesize(const Abstraction& abs, const std::vector<int>& labels) {
    CheatSheet sheet;
    sheet.number.assign(MEMS * CELLS, -1);
    sheet.move.assign(MEMS * CELLS, -1);

    for (int cell = 0; cell < CELLS; cell++) {
        sheet.number[D * CELLS + cell] = 0;
    }

    std::vector<int> newBoxes;
    int round = 0;
    while (true) {
        round = round + 1;
        newBoxes.clear();

        for (int mem = A; mem <= C; mem++) {
            for (int cell = 0; cell < CELLS; cell++) {
                int box = mem * CELLS + cell;
                if (sheet.number[box] != -1) continue;

                for (int m = 0; m < MOVES; m++) {
                    if (goodMove(mem, cell, m, abs, labels, sheet.number)) {
                        sheet.move[box] = m;
                        newBoxes.push_back(box);
                        break;
                    }
                }
            }
        }

        if (newBoxes.empty()) break;
        for (int box : newBoxes) sheet.number[box] = round;
        sheet.rounds = round;
        std::cout << "  round " << round << ": " << newBoxes.size() << " new pairs\n";
    }
    return sheet;
}

bool canWin(const CheatSheet& sheet, int mem, int cell) {
    if (cell == OUT) return false;
    return sheet.number[mem * CELLS + cell] != -1;
}

double winningStartPercent(const CheatSheet& sheet, const std::vector<int>& labels) {
    int count = 0;
    for (int cell = 0; cell < CELLS; cell++) {
        int mem = newMemory(A, cell, labels);
        if (canWin(sheet, mem, cell)) count++;
    }
    return 100.0 * count / CELLS;
}
