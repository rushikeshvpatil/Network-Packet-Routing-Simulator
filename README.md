# Network Packet Routing Simulator (NetRoute)

A full-stack network routing and minimum spanning tree simulator pairing a modular **C++17 graph engine** with an **Express REST API** and interactive **D3.js** topology visualizer.

**Live Demo:** [http://3.26.38.61:5002](http://3.26.38.61:5002)

![NetRoute Demo](docs/demo.gif)

## Features

- **Shortest Path (1-to-1 & 1-to-All):** Dijkstra's algorithm optimizing either latency (`ms`) or link cost (`USD`).
- **Minimum Spanning Tree (Prim & Kruskal):** Compute latency- or cost-optimized spanning trees and compare Prim vs. Kruskal side by side.
- **Interactive D3.js Topology UI:** Force-directed graph with path highlighting, MST highlighting, zoom/pan, node inspector, and edge label toggles.
- **Live Topology Editing:** Add or delete routers and links at runtime with persistence back to `Data.json`.
- **Dual Mode (REST + CLI):** Run the compiled C++ binary interactively via menu CLI or headless via REST API arguments.

## Architecture

```mermaid
flowchart LR
    UI["D3.js Web UI (index.html)"] -->|POST /shortest-path, /dijkstra-all, /mst/*, /save-data| API["Express Server (backend.js :5002)"]
    API -->|exec child_process| CPP["C++17 Engine (MAIN/main.cpp)"]
    CLI["Terminal Menu CLI"] --> CPP
    CPP -->|Read / Persist| DATA[("Data.json")]
    CPP --> SP["Dijkstra (shortest_path.cpp)"]
    CPP --> MST["Prim & Kruskal + DSU (mst.cpp, utils.cpp)"]
```

## Key Design Decisions

- **Single C++ Engine for CLI & Web:** All graph algorithms (`Dijkstra`, `Prim`, `Kruskal`, `DSU`) remain in C++ (`MAIN/`) without duplicating routing logic in JavaScript.
- **Sparse Dynamic Representation (`unordered_map`):** Adjacency lists and node labels use `unordered_map<long long, ...>` so arbitrary node IDs and runtime node/edge insertions/deletions work without rebuilding dense matrices.
- **Dual Optimization Criteria:** Every edge stores both `latency_ms` and `cost_usd`, selected via a single `filter` parameter across all shortest-path and MST routines.

## Verified Benchmarks (`MAIN/benchmark.cpp`)

Cross-verified directly against `dijkstraForAll`, `shortestPathForOne`, `Prim`, and `Kruskal` on connected synthetic topologies (`10K`–`100K` nodes, up to `200K` edges; MinGW `g++ 6.3.0`, Windows):

| Nodes | Edges | Build | Dijkstra (1-to-All) | Shortest Path (1-to-1) | Prim MST | Kruskal MST | Prim == Kruskal |
|---:|---:|---|---:|---:|---:|---:|:---:|
| 10,000 | 20,000 | `-O2` | `10.52 ms` | `15.42 ms` | `17.00 ms` | `17.00 ms` | PASS (`569794`) |
| 50,000 | 100,000 | `-O2` | `80.04 ms` | `111.46 ms` | `116.76 ms` | `107.07 ms` | PASS (`2895228`) |
| 100,000 | 200,000 | `-O2` | `198.04 ms` | `243.31 ms` | `277.52 ms` | `235.77 ms` | PASS (`5762329`) |
| 50,000 | 100,000 | `-O0` | `702.00 ms` | `637.01 ms` | `601.36 ms` | `664.94 ms` | PASS (`2895228`) |
| 100,000 | 200,000 | `-O0` | `1011.79 ms` | `1179.53 ms` | `1296.55 ms` | `1419.85 ms` | PASS (`5762329`) |

## Setup & Run Locally

### Prerequisites

- `g++` with C++17 support
- Node.js (v18+ recommended) and `npm`

### 1. Compile the C++ Engine

Note: `-I. -IMAIN` is required so `MAIN/utils.h` resolves `json.hpp` at the repo root.

```bash
# Windows (produces main.exe expected by backend.js)
g++ -std=c++17 -O2 -I. -IMAIN MAIN/main.cpp MAIN/shortest_path.cpp MAIN/mst.cpp MAIN/utils.cpp -o main.exe

# Linux / macOS (produces ./MAIN/network_main expected by backend.js)
g++ -std=c++17 -O2 -I. -IMAIN MAIN/main.cpp MAIN/shortest_path.cpp MAIN/mst.cpp MAIN/utils.cpp -o MAIN/network_main
```

### 2. Install & Start Server

```bash
npm install
cp .env.example .env   # Optional: defaults to PORT=5002
npm start
```

Open `http://localhost:5002`.

### 3. Run Benchmarks

```bash
g++ -std=c++17 -O2 -I. -IMAIN MAIN/benchmark.cpp MAIN/shortest_path.cpp MAIN/mst.cpp MAIN/utils.cpp -o benchmark.exe
./benchmark.exe
```

## API Endpoints

- `POST /shortest-path` — `{ from, to, filter }`
- `POST /dijkstra-all` — `{ src, filter }`
- `POST /mst/prim` — `{ filter }`
- `POST /mst/kruskal` — `{ filter }`
- `POST /save-data` — `{ nodes, links }`

## License

MIT
