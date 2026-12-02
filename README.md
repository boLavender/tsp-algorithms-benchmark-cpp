# Traveling Salesman Problem (TSP) — 5 Solvers Benchmark in C++

Implementation and empirical comparison of **5 exact, heuristic, and metaheuristic TSP algorithms** in C++, paired with Python route & convergence visualization scripts.

## Implemented Algorithms

| # | File | Algorithm | Paradigm |
| :---: | :--- | :--- | :--- |
| 1 | `src/01_exhaustive.cpp` | Exhaustive Search (Brute Force) | Exact (`O(n!)`) |
| 2 | `src/02_greedy.cpp` | Nearest-Neighbor Greedy | Constructive Heuristic (`O(n²)`) |
| 3 | `src/03_dp.cpp` | Held-Karp Dynamic Programming | Exact Bitmask DP (`O(n² · 2ⁿ)`) |
| 4 | `src/04_aco.cpp` | Ant Colony Optimization (ACO) | Swarm Metaheuristic |
| 5 | `src/05_elastic_net.cpp` | Elastic Net Neural Approach | Iterative Geometric Deformation |

## Sample Route Visualizations

| Dataset 1 (Exhaustive) | Dataset 1 (Greedy) |
| :---: | :---: |
| ![dt01 exhaustive](figures/fig_dt01_hw1.png) | ![dt01 greedy](figures/fig_dt01_hw2.png) |

## Build & Run

```bash
# Compile any solver with g++ (C++17)
g++ -O2 -std=c++17 src/03_dp.cpp -o dp
g++ -O2 -std=c++17 src/04_aco.cpp -o aco
g++ -O2 -std=c++17 src/05_elastic_net.cpp -o elastic_net

# Visualize route or Elastic Net convergence animation
python visualization/plot_route.py
python visualization/make_gif.py
```
