#include "graph.h"
#include "graph_gen.h"
#include <iostream>
#include <map>
#include <set>
#include <vector>
#include <ranges>
#include <algorithm>
#include <iomanip>

template <graph::graph_type type>
auto print_graph = [](const graph::adj_list<type>& g) {
    for (auto [src, dst] : g.get_edges_as_pairs()) {
        std::cout << "(" << src << ", " << dst << ")\n";
    }
};

auto to_canonical = [](const auto& g) {
    std::set<std::pair<graph::vertex, graph::vertex>> edges;
    for (const auto v : g.get_vertices()) {
        for (const auto& nbh : g.get_neighbors(v)) {
            if (v < nbh.dst) { // normalization (i.e. canonicalization)
                edges.insert({v, nbh.dst});
            }
        }
    }
    return edges;
};

struct DSU {
    std::vector<int> parent;
    DSU(int n) : parent(n, -1) {}
    int find(int i) {
        if (parent[i] == -1) return i;
        return parent[i] = find(parent[i]);
    }
    bool unite(int i, int j) {
        int s1 = find(i);
        int s2 = find(j);
        if (s1 != s2) {
            parent[s1] = s2;
            return true;
        }
        return false;
    }
};

void list_all_spanning_trees() {
    std::vector<std::pair<graph::vertex, graph::vertex>> k5_edges;
    for (graph::vertex i = 0; i < 5; ++i) {
        for (graph::vertex j = i + 1; j < 5; ++j) {
            k5_edges.push_back({i, j});
        }
    }

    size_t tree_count = 0;
    int n = k5_edges.size();

    std::cout << "Listing All 125 Spanning Trees of K5\n";
    for (int i{}; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            for (int k = j + 1; k < n; ++k) {
                for (int l = k + 1; l < n; ++l) {
                    DSU dsu(5);
                    if (dsu.unite(k5_edges[i].first, k5_edges[i].second) &&
                        dsu.unite(k5_edges[j].first, k5_edges[j].second) &&
                        dsu.unite(k5_edges[k].first, k5_edges[k].second) &&
                        dsu.unite(k5_edges[l].first, k5_edges[l].second)) {
                        
                        std::cout << "Tree #" << ++tree_count << ":\n";
                        std::cout << "(" << k5_edges[i].first << ", " << k5_edges[i].second << ")\n";
                        std::cout << "(" << k5_edges[j].first << ", " << k5_edges[j].second << ")\n";
                        std::cout << "(" << k5_edges[k].first << ", " << k5_edges[k].second << ")\n";
                        std::cout << "(" << k5_edges[l].first << ", " << k5_edges[l].second << ")\n\n";
                    }
                }
            }
        }
    }
}

void print_uniformity_analysis(const std::map<std::set<std::pair<graph::vertex, graph::vertex>>, size_t>& seen, size_t num_iter) {
    double min_pct {100.0};
    double max_pct {0.0};
    
    for (const auto& [tree, count] : seen) {
        double pct = (static_cast<double>(count) / num_iter) * 100.0;
        min_pct = std::min(min_pct, pct);
        max_pct = std::max(max_pct, pct);
    }

    std::cout << "Unique trees found: " << seen.size() << " / 125\n";
    std::cout << "Expected probability per tree: 0.80%\n";
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Minimum observed probability:  " << min_pct << "%\n";
    std::cout << "Maximum observed probability:  " << max_pct << "%\n\n";
}

void test_aldous_broder(size_t num_iter) {
    std::cout << "Testing Aldous-Broder Distribution...\n";
    graph::adj_list<graph::graph_type::undirected> g {
        graph::generate_random_uniform_graph<graph::graph_type::undirected>(5, 10, false)
    };
    
    std::map<std::set<std::pair<graph::vertex, graph::vertex>>, size_t> seen{};

    for (size_t i{}; i < num_iter; i++) {
        auto spant_g = graph::generate_uniform_spanning_tree_ab(g);
        seen[to_canonical(spant_g)]++;
    }
    print_uniformity_analysis(seen, num_iter);
}

void test_wilson(size_t num_iter) {
    std::cout << "Testing Wilson Distribution...\n";
    graph::adj_list<graph::graph_type::undirected> g {
        graph::generate_random_uniform_graph<graph::graph_type::undirected>(5, 10, false)
    };
    
    std::map<std::set<std::pair<graph::vertex, graph::vertex>>, size_t> seen{};

    for (size_t i{}; i < num_iter; i++) {
        auto spant_g = graph::generate_uniform_spanning_tree_wilson(g);
        seen[to_canonical(spant_g)]++;
    }
    print_uniformity_analysis(seen, num_iter);
}

void test_up_down_walk(size_t num_iter) {
    std::cout << "Testing Up-Down Walk (Markov Chain) Distribution...\n";
    graph::adj_list<graph::graph_type::undirected> g {
        graph::generate_random_uniform_graph<graph::graph_type::undirected>(5, 10, false)
    };
    
    std::map<std::set<std::pair<graph::vertex, graph::vertex>>, size_t> seen{};
    auto spant_g = graph::generate_uniform_spanning_tree_wilson(g);

    for (size_t i = 0; i < num_iter; ++i) {
        up_down_walk(g, spant_g);
        seen[to_canonical(spant_g)]++;
    }
    print_uniformity_analysis(seen, num_iter);
}

int main() {

    list_all_spanning_trees();
    size_t iterations = 1500000;

    test_aldous_broder(iterations);
    test_wilson(iterations);
    test_up_down_walk(iterations);
    return 0;
}