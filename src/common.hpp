#pragma once

const double PI = 3.14159265358979323846;

const int N1 = 100;
const int N2 = 100;
const int N3 = 30;
const int CELLS = N1 * N2 * N3;
const int MOVES = 15;
const int MEMS = 5;
const int OUT = -1;

const double H1 = 0.1;
const double H2 = 0.1;
const double H3 = 2 * PI / N3;

struct State {
    double x1, x2, x3;
};

struct Input {
    double u1, u2;
};

double wrap(double angle);
State f(State x, Input u, State w);
int q(State x);
Input p(int m);
State centre(int cell);
