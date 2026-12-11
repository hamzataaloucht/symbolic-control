# Symbolic Control: Robot and Thermostat

Computation Theory project, UM6P College of Computing, Fall 2026.

## Team

- Amine: specification
- Yahya: abstraction
- Hamza: synthesis
- Oussama: simulation
- Houssam: thermostat

## Part 1: Robot

The robot must go to **R1 or R2** (only one), then to **R3**, without touching **R4** or leaving the map, whatever the wind does.

![Animation](docs/animation.gif)

```
make robot && ./robot
python3 python/plot.py
python3 python/animate.py
```

- Synthesis: 33 rounds (paper: 35)
- 72 % of start cells can win
- 50 / 50 runs from (6.8, 9, 0) succeed

| Two starts | 50 runs with wind |
|---|---|
| ![Figure 6](docs/figure6.png) | ![Figure 7](docs/figure7.png) |

## Part 2: Thermostat

Keep the temperature in a safe range forever: compute the **winning domain** (safety fixed point) and the **maximal safety controller** (every admissible input of every winning state).

```
g++ -std=c++17 -O3 -pthread thermostat/thermostat.cpp -o thermo
./thermo single             # one room
./thermo building 3 11      # N rooms, N = 3 ... 11, all CPU cores
./thermo building 3 9 1     # same on 1 core, for comparison
python3 thermostat/plot.py
```

- One room: heater ON when cold, ON or OFF in the middle, OFF when hot; all three cells are winning.
- N rooms: 100 % of the states are winning for every N, fixed point after one round.
- Largest N: **11** (10^11 states) in 7.7 min, 12.2 GB peak memory (MacBook Pro M4 Pro, 24 GB, 12 threads). N = 12 would need about 125 GB.
- Multi-threading: N = 9 takes 15.6 s on 1 thread and 3.9 s on 12 threads.

- **Any N, without listing the states** (`ring` mode): a room only depends on its two neighbours, so the fixed point and the maximal controller are computed on the 1000 neighbourhoods of one room (3000 table entries, about 16 µs, the same for every N). Same winning domain and same controller as the explicit method for N = 3 ... 11. Closed loop: 10^8 rooms, 100 steps, 13.6 s, 1.6 GB, every room stays in [17, 22].

```
./thermo ring 100000000 100   # N rooms, 100 simulation steps
```

| Total time | Peak memory |
|---|---|
| ![Time](docs/thermostat_time.png) | ![Memory](docs/thermostat_memory.png) |

Python needs `pip install matplotlib`.
