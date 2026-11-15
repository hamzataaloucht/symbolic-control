# Symbolic Control of a Mobile Robot

Computation Theory project, UM6P College of Computing, Fall 2026.

The robot must go to **R1 or R2** (only one), then to **R3**, without touching **R4** or leaving the map, whatever the wind does.

![Animation](docs/animation.gif)

## Team

- Amine: specification
- Yahya: abstraction
- Hamza: synthesis
- Oussama: simulation
- Houssam: thermostat

The thermostat part goes in the `thermostat/` folder.

## Run

```
make robot && ./robot
python3 python/plot.py
python3 python/animate.py
```

Python needs `pip install matplotlib`.

## Results

- Synthesis: 33 rounds (paper: 35)
- 72 % of start cells can win
- 50 / 50 runs from (6.8, 9, 0) succeed

| Two starts | 50 runs with wind |
|---|---|
| ![Figure 6](docs/figure6.png) | ![Figure 7](docs/figure7.png) |
