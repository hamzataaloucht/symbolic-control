// thermostat.cpp
//
// Safety synthesis for the thermostat: one room, then N rooms in a ring.
// Each case goes through the same three steps:
//   abstraction        -> a finite model of where each state may go,
//   winning domain     -> the safety fixed point,
//   maximal controller -> for every winning state, every input that keeps all successors winning.
//
// The N-room building is solved twice:
//   building      -> explicit: one bit per state, every state visited (up to N = 11 on 24 GB);
//   ring          -> the same fixed point and the same maximal controller, computed on the
//                    1000 neighbourhoods of a room, so no state is listed; then all N rooms are
//                    simulated in closed loop.
//
// Build with -pthread so the N-room computation runs on all CPU cores:
//   g++ -std=c++17 -O3 -pthread thermostat.cpp -o thermo

#include <sys/resource.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <vector>

using namespace std;

// Wall-clock seconds elapsed since `start`.
double secondsSince(chrono::steady_clock::time_point start) {
    return chrono::duration<double>(chrono::steady_clock::now() - start).count();
}

// Peak memory used by the whole program so far, in GB, as reported by the operating system.
// macOS reports bytes, Linux reports kilobytes.
double peakMemoryGB() {
    struct rusage usage;
    getrusage(RUSAGE_SELF, &usage);
#ifdef __APPLE__
    return usage.ru_maxrss / 1e9;
#else
    return usage.ru_maxrss / 1e6;
#endif
}

// =====================================================================
// One room: 3 cells, heater off (0) or on (1), outside temperature w in [10, 15]
// =====================================================================

// One step of the room model: x = room temperature, u = heater, w = outside temperature.
double roomNext(double x, int u, double w) {
    return x + 0.1 * (w - x) + u * 0.2 * (30 - x);
}

// Safety synthesis for one room kept in [17, 23], split into cells [17,19), [19,21), [21,23].
void oneRoom() {
    // Abstraction. The model grows with x and with w (monotone), so the coldest start with the
    // coldest outside gives the lowest landing and the hottest with the hottest the highest.
    // landing[cell][u] lists the cells that interval touches; -1 means it can leave [17, 23].
    auto start = chrono::steady_clock::now();
    vector<int> landing[3][2];
    for (int cell = 0; cell < 3; cell++) {
        for (int u = 0; u < 2; u++) {
            double low = roomNext(17 + 2 * cell, u, 10);
            double high = roomNext(19 + 2 * cell, u, 15);
            if (low < 17 || high > 23) {
                landing[cell][u].push_back(-1);
            }
            for (int c = 0; c < 3; c++) {
                if (high >= 17 + 2 * c && low < 19 + 2 * c) {
                    landing[cell][u].push_back(c);
                }
            }
        }
    }
    double tAbs = secondsSince(start);

    // Winning domain. Starting from every cell, a cell is removed when none of its inputs keeps all
    // landings inside the current domain; this repeats until a round removes nothing.
    start = chrono::steady_clock::now();
    bool win[3] = {true, true, true};
    bool changed = true;
    while (changed) {
        changed = false;
        bool next[3] = {win[0], win[1], win[2]};
        for (int cell = 0; cell < 3; cell++) {
            if (!win[cell]) {
                continue;
            }
            bool hasInput = false;
            for (int u = 0; u < 2; u++) {
                bool inside = true;
                for (int c : landing[cell][u]) {
                    if (c == -1 || !win[c]) {
                        inside = false;
                    }
                }
                if (inside) {
                    hasInput = true;
                }
            }
            if (!hasInput) {
                next[cell] = false;
                changed = true;
            }
        }
        for (int cell = 0; cell < 3; cell++) {
            win[cell] = next[cell];
        }
    }
    double tWin = secondsSince(start);

    // Maximal controller: an input is allowed in a winning cell when all its landings are winning.
    start = chrono::steady_clock::now();
    bool allowed[3][2];
    for (int cell = 0; cell < 3; cell++) {
        for (int u = 0; u < 2; u++) {
            allowed[cell][u] = win[cell];
            for (int c : landing[cell][u]) {
                if (c == -1 || !win[c]) {
                    allowed[cell][u] = false;
                }
            }
        }
    }
    double tCtrl = secondsSince(start);

    const string names[3] = {"[17,19)", "[19,21)", "[21,23]"};
    for (int cell = 0; cell < 3; cell++) {
        cout << names[cell] << (win[cell] ? "  winning, allowed inputs:" : "  not winning");
        if (allowed[cell][0]) {
            cout << " off";
        }
        if (allowed[cell][1]) {
            cout << " on";
        }
        cout << "\n";
    }
    cout << "Time: abstraction " << tAbs << " s + winning domain " << tWin << " s + controller " << tCtrl
         << " s = " << tAbs + tWin + tCtrl << " s\n";
}

// =====================================================================
// N rooms in a ring: 10 cells of 0.5 °C per room, heater 0, 0.3 or 0.6
// =====================================================================

const double ALPHA = 0.45, BETA = 0.045, GAMMA = 0.09, T_OUT = -1, T_HEAT = 50;
const double HEAT[3] = {0.0, 0.3, 0.6};

// One step of one room: it exchanges heat with both neighbours, loses heat outside,
// and gains heat from its heater u.
double nextTemp(double left, double me, double right, double u) {
    return me + ALPHA * (left + right - 2 * me) + BETA * (T_OUT - me) + GAMMA * (T_HEAT - me) * u;
}

// Abstraction tables. A room's next temperature depends only on (left cell a, its cell b, right cell c,
// its heater u), so 10 x 10 x 10 x 3 cases describe every room of every state, whatever N is.
// The model is monotone, so the lowest landing comes from the lowest corner and the highest from the
// highest corner. lowCell / highCell hold the range of cells reached, ok tells whether that range stays
// in [17, 22], and okCount how many heater levels are ok. The successor box of a full state under a
// heater vector is the product of these ranges, room by room.
int lowCell[10][10][10][3];
int highCell[10][10][10][3];
bool ok[10][10][10][3];
int okCount[10][10][10];

void buildAbstraction() {
    for (int a = 0; a < 10; a++) {
        for (int b = 0; b < 10; b++) {
            for (int c = 0; c < 10; c++) {
                okCount[a][b][c] = 0;
                for (int u = 0; u < 3; u++) {
                    double low = nextTemp(17 + 0.5 * a, 17 + 0.5 * b, 17 + 0.5 * c, HEAT[u]);
                    double high = nextTemp(17.5 + 0.5 * a, 17.5 + 0.5 * b, 17.5 + 0.5 * c, HEAT[u]);
                    ok[a][b][c][u] = (low >= 17 && high <= 22);
                    lowCell[a][b][c][u] = (int)floor((low - 17) / 0.5);
                    highCell[a][b][c][u] = min(9, (int)floor((high - 17) / 0.5));
                    if (ok[a][b][c][u]) {
                        okCount[a][b][c]++;
                    }
                }
            }
        }
    }
}

// A state of N rooms is stored as its N cells (digits 0..9). Its index in the winning domain is the
// number those digits form in base 10, room 0 being the last digit. nextDigits moves to the next state.
void nextDigits(vector<int>& d) {
    for (int i = 0; i < (int)d.size(); i++) {
        d[i]++;
        if (d[i] < 10) {
            return;
        }
        d[i] = 0;
    }
}

vector<int> toDigits(long long s, int N) {
    vector<int> d(N);
    for (int i = 0; i < N; i++) {
        d[i] = s % 10;
        s /= 10;
    }
    return d;
}

long long toState(const vector<int>& d) {
    long long s = 0;
    for (int i = (int)d.size() - 1; i >= 0; i--) {
        s = s * 10 + d[i];
    }
    return s;
}

// Whether heater vector u is safe in state d: every room's range must stay in [17, 22] and every cell
// of the resulting successor box must belong to the winning domain W.
bool inputIsSafe(const vector<int>& d, const vector<int>& u, const vector<bool>& W) {
    int N = d.size();
    vector<int> lo(N), hi(N);
    for (int i = 0; i < N; i++) {
        int a = d[(i + N - 1) % N], b = d[i], c = d[(i + 1) % N];
        if (!ok[a][b][c][u[i]]) {
            return false;
        }
        lo[i] = lowCell[a][b][c][u[i]];
        hi[i] = highCell[a][b][c][u[i]];
    }

    vector<int> cell = lo;
    while (true) {
        if (!W[toState(cell)]) {
            return false;
        }
        int i = 0;
        while (i < N && cell[i] == hi[i]) {
            cell[i] = lo[i];
            i++;
        }
        if (i == N) {
            return true;
        }
        cell[i]++;
    }
}

// Number of safe heater vectors in state d, i.e. the size of the maximal controller's set for d.
// While W is the whole box [17, 22]^N, a vector is safe exactly when every room's range is ok, so the
// safe vectors are all combinations of each room's ok levels and their number is a product.
// Once W is smaller, that shortcut no longer holds and every vector is checked with inputIsSafe.
long long countSafeInputs(const vector<int>& d, const vector<bool>& W, bool wholeBox) {
    int N = d.size();
    if (wholeBox) {
        long long count = 1;
        for (int i = 0; i < N; i++) {
            count *= okCount[d[(i + N - 1) % N]][d[i]][d[(i + 1) % N]];
        }
        return count;
    }

    long long count = 0;
    vector<int> u(N, 0);
    while (true) {
        if (inputIsSafe(d, u, W)) {
            count++;
        }
        int i = 0;
        while (i < N && u[i] == 2) {
            u[i] = 0;
            i++;
        }
        if (i == N) {
            return count;
        }
        u[i]++;
    }
}

// Multi-threading. The states are cut into `threads` equal slices and each CPU core handles one slice
// at the same time. work(t, first, last) receives the thread number t and the states [first, last).
// The slices never write to shared data while they run, so no locking is needed.
template <class Work>
void forEachSlice(long long states, int threads, Work work) {
    vector<thread> pool;
    for (int t = 0; t < threads; t++) {
        long long first = states * t / threads;
        long long last = states * (t + 1) / threads;
        pool.emplace_back(work, t, first, last);
    }
    for (thread& worker : pool) {
        worker.join();
    }
}

// Safety synthesis for N rooms, kept in [17, 22]^N, using `threads` CPU cores.
// Prints and saves the time of each step and the memory.
void building(int N, int threads, ofstream& csv) {
    long long states = 1, inputs = 1;
    for (int i = 0; i < N; i++) {
        states *= 10;
        inputs *= 3;
    }

    // Abstraction
    auto start = chrono::steady_clock::now();
    buildAbstraction();
    double tAbs = secondsSince(start);

    // Winning domain (Algorithm 1). W holds one bit per state. Starting from every state, a state is
    // removed when it has no safe heater vector; this repeats until a round removes nothing.
    start = chrono::steady_clock::now();
    vector<bool> W(states, true);
    bool wholeBox = true;
    int rounds = 0;
    while (true) {
        rounds++;
        // Each slice only reads W and lists the states it would remove; W is updated after all
        // slices are done, so every state of a round is judged against the same W.
        vector<vector<long long>> removed(threads);
        forEachSlice(states, threads, [&](int t, long long first, long long last) {
            vector<int> d = toDigits(first, N);
            for (long long s = first; s < last; s++, nextDigits(d)) {
                if (W[s] && countSafeInputs(d, W, wholeBox) == 0) {
                    removed[t].push_back(s);
                }
            }
        });

        bool anyRemoved = false;
        for (const vector<long long>& slice : removed) {
            for (long long s : slice) {
                W[s] = false;
                anyRemoved = true;
            }
        }
        if (!anyRemoved) {
            break;
        }
        wholeBox = false;
    }
    double tWin = secondsSince(start);

    // Maximal controller. For every winning state, its set of safe heater vectors is fixed by the
    // abstraction tables and W; it is built here for every state and its size is counted.
    start = chrono::steady_clock::now();
    vector<long long> winningPerSlice(threads, 0), pairsPerSlice(threads, 0);
    forEachSlice(states, threads, [&](int t, long long first, long long last) {
        long long winning = 0, pairs = 0;
        vector<int> d = toDigits(first, N);
        for (long long s = first; s < last; s++, nextDigits(d)) {
            if (W[s]) {
                winning++;
                pairs += countSafeInputs(d, W, wholeBox);
            }
        }
        winningPerSlice[t] = winning;
        pairsPerSlice[t] = pairs;
    });
    long long winning = 0, pairs = 0;
    for (int t = 0; t < threads; t++) {
        winning += winningPerSlice[t];
        pairs += pairsPerSlice[t];
    }
    double tCtrl = secondsSince(start);

    // Memory: the winning domain is the only structure that grows with N (one bit per state);
    // the peak is measured by the operating system for the whole program.
    double total = tAbs + tWin + tCtrl;
    double domainGB = states / 8.0 / 1e9;
    double peakGB = peakMemoryGB();

    cout << "N = " << N << " (" << threads << (threads == 1 ? " thread): " : " threads): ") << states
         << " states, fixed point after " << rounds << " round(s), " << 100.0 * winning / states
         << " % winning, " << pairs << " (state, safe input) pairs\n"
         << "  time: abstraction " << tAbs << " s + winning domain " << tWin << " s + controller " << tCtrl
         << " s = " << total << " s\n"
         << "  memory: winning domain " << domainGB << " GB, peak " << peakGB << " GB\n";

    csv << N << "," << threads << "," << states << "," << inputs << "," << rounds << "," << winning << ","
        << pairs << "," << tAbs << "," << tWin << "," << tCtrl << "," << total << "," << domainGB << ","
        << peakGB << endl;
}

// =====================================================================
// N rooms without listing the states: local synthesis
// =====================================================================
//
// Why this gives exactly the winning domain and the maximal controller of the N-room abstraction:
//  1. Room i's next temperature only involves (left, own, right, own heater), and every temperature
//     coefficient is positive, so ok[a][b][c][u] is exact: level u keeps EVERY point of the
//     neighbourhood (a, b, c) inside [17, 22] if ok, and the corner that breaks it exists if not.
//  2. A heater vector keeps a state inside the box B = [17, 22]^N exactly when every room's level is ok
//     for its own neighbourhood. Rooms choose their levels independently, so
//     x is in Pre(B)  <=>  every room of x has at least one ok level.
//  3. If every one of the 1000 neighbourhoods has an ok level, then Pre(B) = B: Algorithm 1 stops
//     after one round with S* = B, for every N >= 3.
//  4. The maximal controller C(x) = {u : all successors in S*} is then exactly the product of the rooms'
//     ok lists, A_1(x) x ... x A_N(x): the 3000-entry table ok is the controller, for every N.

// Step 3: whether all 1000 neighbourhoods have at least one ok level.
bool everyNeighbourhoodHasOkLevel() {
    for (int a = 0; a < 10; a++) {
        for (int b = 0; b < 10; b++) {
            for (int c = 0; c < 10; c++) {
                if (okCount[a][b][c] == 0) {
                    return false;
                }
            }
        }
    }
    return true;
}

// Cell of a temperature in [17, 22]: 10 cells of 0.5 degree, 22 itself belongs to the last cell.
int cellOf(double t) {
    return min(9, (int)floor((t - 17) / 0.5));
}

// Closed loop on the real model with N rooms for `steps` steps. Rooms start at random temperatures in
// [17, 22]; at every step each room reads its neighbourhood's cells and applies a random level from its
// ok list (any choice allowed by the maximal controller). The rooms are split between `threads` CPU
// cores. Returns the lowest and highest temperature reached.
pair<double, double> simulate(long long N, int steps, int threads) {
    vector<double> T(N), next(N);
    mt19937_64 seed(2026);
    uniform_real_distribution<double> start(17, 22);
    for (long long i = 0; i < N; i++) {
        T[i] = start(seed);
    }

    vector<double> lowest(threads, 22), highest(threads, 17);
    for (int t = 0; t < steps; t++) {
        forEachSlice(N, threads, [&](int thread, long long first, long long last) {
            mt19937_64 rng(1000003 * t + thread);
            double low = 22, high = 17;
            for (long long i = first; i < last; i++) {
                long long left = (i == 0) ? N - 1 : i - 1;
                long long right = (i == N - 1) ? 0 : i + 1;
                int a = cellOf(T[left]), b = cellOf(T[i]), c = cellOf(T[right]);

                // Pick the k-th ok level, k random.
                int k = rng() % okCount[a][b][c];
                int u = 0;
                while (!ok[a][b][c][u] || k > 0) {
                    if (ok[a][b][c][u]) {
                        k--;
                    }
                    u++;
                }

                next[i] = nextTemp(T[left], T[i], T[right], HEAT[u]);
                low = min(low, next[i]);
                high = max(high, next[i]);
            }
            lowest[thread] = min(lowest[thread], low);
            highest[thread] = max(highest[thread], high);
        });
        T.swap(next);
    }
    return {*min_element(lowest.begin(), lowest.end()), *max_element(highest.begin(), highest.end())};
}

// Local synthesis for N rooms, then a closed-loop simulation of all N rooms.
void ring(long long N, int steps, int threads) {
    // Abstraction: the 3000-entry local table.
    auto start = chrono::steady_clock::now();
    buildAbstraction();
    double tAbs = secondsSince(start);

    // Winning domain: one round of Algorithm 1 on B, checked on the 1000 neighbourhoods.
    start = chrono::steady_clock::now();
    bool wholeBox = everyNeighbourhoodHasOkLevel();
    double tWin = secondsSince(start);
    if (!wholeBox) {
        cout << "Some neighbourhood has no ok level: the winning domain is not the whole box, "
             << "use ./thermo building.\n";
        return;
    }

    // Maximal controller: the table itself. Summary of what it allows.
    start = chrono::steady_clock::now();
    int allowed[3] = {0, 0, 0}, allThree = 0;
    for (int a = 0; a < 10; a++) {
        for (int b = 0; b < 10; b++) {
            for (int c = 0; c < 10; c++) {
                for (int u = 0; u < 3; u++) {
                    allowed[u] += ok[a][b][c][u];
                }
                allThree += (okCount[a][b][c] == 3);
            }
        }
    }
    double tCtrl = secondsSince(start);

    double margin = 1 - 2 * ALPHA - BETA - GAMMA * HEAT[2];
    cout << "N = " << N << " rooms, 10^" << N << " states\n"
         << "  monotone: smallest coefficient of a room's own temperature = " << margin << " > 0\n"
         << "  winning domain: all 1000 neighbourhoods have an ok level, so every state is winning\n"
         << "  maximal controller: level 0 allowed in " << allowed[0] << ", 0.3 in " << allowed[1]
         << ", 0.6 in " << allowed[2] << ", all three in " << allThree << " of 1000 neighbourhoods\n"
         << "  time: abstraction " << tAbs << " s + winning domain " << tWin << " s + controller " << tCtrl
         << " s = " << tAbs + tWin + tCtrl << " s\n";

    start = chrono::steady_clock::now();
    auto [lowest, highest] = simulate(N, steps, threads);
    double tSim = secondsSince(start);
    cout << "  closed loop: " << N << " rooms x " << steps << " steps with random allowed levels in " << tSim
         << " s, temperatures stayed in [" << lowest << ", " << highest << "]"
         << ((lowest >= 17 && highest <= 22) ? "  -> safe\n" : "  -> UNSAFE\n") << "  peak memory "
         << peakMemoryGB() << " GB\n";
}

int main(int argc, char** argv) {
    string mode = (argc > 1) ? argv[1] : "";

    if (mode == "single") {
        oneRoom();
    } else if (mode == "building") {
        int from = (argc > 2) ? stoi(argv[2]) : 3;
        int to = (argc > 3) ? stoi(argv[3]) : 8;
        int threads = (argc > 4) ? stoi(argv[4]) : (int)thread::hardware_concurrency();
        threads = max(1, threads);

        filesystem::create_directories("output");
        string filename = "output/building_" + to_string(threads) + "threads.csv";
        ofstream csv(filename);
        csv << "N,threads,states,inputs,rounds,winning,pairs,abstraction_s,domain_s,controller_s,total_s,"
               "domain_GB,peak_GB\n";
        for (int N = from; N <= to; N++) {
            building(N, threads, csv);
        }
        cout << "Saved " << filename << "\n";
    } else if (mode == "ring") {
        long long N = (argc > 2) ? stoll(argv[2]) : 1000000;
        int steps = (argc > 3) ? stoi(argv[3]) : 100;
        int threads = (argc > 4) ? stoi(argv[4]) : (int)thread::hardware_concurrency();
        if (N < 3) {
            cout << "N must be at least 3 (a ring)\n";
        } else {
            ring(N, steps, max(1, threads));
        }
    } else {
        cout << "Usage: ./thermo single\n"
             << "       ./thermo building <from N> <to N> [threads]\n"
             << "       ./thermo ring <N> [steps] [threads]\n";
    }
    return 0;
}
