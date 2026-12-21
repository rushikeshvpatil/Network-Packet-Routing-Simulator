#include <chrono>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include "mst.h"
#include "shortest_path.h"
#include "utils.h"

using namespace std;

struct GraphFixture {
    unordered_map<long long, string> nodeName;
    unordered_map<long long, vector<tuple<long long, long long, long long>>> adj;
};

static GraphFixture buildConnectedGraph(long long n, long long targetEdges, uint64_t seed) {
    GraphFixture g;
    g.nodeName.reserve(static_cast<size_t>(n));
    g.adj.reserve(static_cast<size_t>(n));

    mt19937_64 rng(seed);
    uniform_int_distribution<long long> latDist(1, 200);
    uniform_int_distribution<long long> costDist(5, 500);

    for (long long i = 0; i < n; ++i) {
        g.nodeName[i] = "Node_" + to_string(i);
    }

    // Spanning backbone ensures connectivity across all n nodes.
    long long edgesAdded = 0;
    for (long long i = 1; i < n; ++i) {
        uniform_int_distribution<long long> parentDist(0, i - 1);
        long long p = parentDist(rng);
        long long lat = latDist(rng);
        long long cost = costDist(rng);
        g.adj[i].push_back({p, lat, cost});
        g.adj[p].push_back({i, lat, cost});
        edgesAdded++;
    }

    uniform_int_distribution<long long> nodeDist(0, n - 1);
    while (edgesAdded < targetEdges) {
        long long u = nodeDist(rng);
        long long v = nodeDist(rng);
        if (u == v) continue;
        long long lat = latDist(rng);
        long long cost = costDist(rng);
        g.adj[u].push_back({v, lat, cost});
        g.adj[v].push_back({u, lat, cost});
        edgesAdded++;
    }
    return g;
}

template <typename Fn>
static double timeMs(Fn &&fn) {
    auto start = chrono::steady_clock::now();
    fn();
    auto end = chrono::steady_clock::now();
    return chrono::duration<double, milli>(end - start).count();
}

int main() {
    const vector<pair<long long, long long>> cases = {
        {10000, 20000},
        {50000, 100000},
        {100000, 200000}
    };

    cout << "Nodes,Edges,DijkstraAll_ms,ShortestPath1to1_ms,Prim_ms,Kruskal_ms,ReachedNodes,PrimCost,KruskalCost,MST_Match\n";

    for (size_t idx = 0; idx < cases.size(); ++idx) {
        long long n = cases[idx].first;
        long long m = cases[idx].second;
        GraphFixture g = buildConnectedGraph(n, m, 42ULL + idx);

        unordered_map<long long, long long> dist;
        double dijkstraAllMs = timeMs([&]() {
            dist = dijkstraForAll(g.nodeName, g.adj, 0, 1);
        });

        // Redirect stdout while running shortestPathForOne since it prints the path string.
        streambuf *origCout = cout.rdbuf();
        ostringstream sink;
        cout.rdbuf(sink.rdbuf());
        double shortestOneMs = timeMs([&]() {
            shortestPathForOne(0, n - 1, g.adj, 1, g.nodeName);
        });
        cout.rdbuf(origCout);

        vector<tuple<long long, long long, long long>> primMst;
        double primMs = timeMs([&]() {
            primMst = Prim(g.adj, 1, false, g.nodeName, false);
        });

        vector<tuple<long long, long long, long long>> kruskalMst;
        double kruskalMs = timeMs([&]() {
            kruskalMst = Kruskal(g.adj, 1, false, g.nodeName, false);
        });

        long long primCost = calculateMSTCost(primMst);
        long long kruskalCost = calculateMSTCost(kruskalMst);
        bool mstMatch = (primCost == kruskalCost) && (static_cast<long long>(primMst.size()) == n - 1);

        cout << n << "," << m << ","
             << dijkstraAllMs << "," << shortestOneMs << ","
             << primMs << "," << kruskalMs << ","
             << dist.size() << "," << primCost << "," << kruskalCost << ","
             << (mstMatch ? "PASS" : "FAIL") << "\n";
    }

    return 0;
}
