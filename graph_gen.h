#pragma once
#include "graph.h"
#include <cstdint>

namespace graph {

template<graph_type type = graph_type::directed>
adj_list<type> generate_random_uniform_graph(
    size_t num_vertices,
    size_t num_edges, 
    bool allow_self_loops) {

    if (type == graph_type::directed && static_cast<float>(num_edges) / num_vertices > num_vertices) { 
        throw std::invalid_argument("In a directed graph, the number of edges must be <=n^2, where n is the number of vertices");
    }

    std::random_device rd;
    std::mt19937 gen(rd());

    adj_list<type> g{};
    for (size_t i{}; i < num_vertices; i++) { g.add_vertex(i); }
    if (num_vertices < 2) { return g; }

    std::uniform_int_distribution<> dis(0, num_vertices - 1);
    
    std::set<std::pair<uint32_t, uint32_t>> seen{};
    uint32_t f{}, s{};
    while (seen.size() < (type == graph_type::directed ? num_edges : 2 * num_edges)) {

        f = dis(gen);
        s = dis(gen);
        if (seen.contains(std::pair(s, f))) { continue; }
        if (!allow_self_loops && f == s)    { continue; }

        g.add_edge(s, f);
        seen.insert(std::pair(s, f));
        if (type == graph_type::undirected) { 
            seen.insert(std::pair(f, s));
        }
    }
    return g;
}

adj_list<graph_type::directed> generate_random_dag(size_t num_vertices, size_t num_edges) {

    if (2 * static_cast<float>(num_edges) / num_vertices > num_vertices - 1) { 
        throw std::invalid_argument("In a dag, the number of edges must be <=n(n-1)/2, where n is the number of vertices");
    }

    std::random_device rd;
    std::mt19937 gen(rd());

    adj_list<graph_type::directed> g{};
    for (size_t i{}; i < num_vertices; i++) { g.add_vertex(i); }

    if (num_vertices < 2) return g; // necesarry?
    std::uniform_int_distribution<> dis(0, num_vertices - 1);
    
    std::set<std::pair<uint32_t, uint32_t>> seen{};
    uint32_t f{}, s{};
    while (seen.size() < num_edges) {
        f = dis(gen);
        for (s = dis(gen); s == f; s = dis(gen));
        g.add_edge(std::min(s, f), std::max(s, f));
        seen.insert(std::pair(std::min(s, f), std::max(s, f)));
    }
    return g;
}

template<graph_type type = graph_type::directed>
adj_list<type> generate_random_forest(size_t num_vertices, size_t num_trees) {

    if (num_vertices < num_trees) { throw std::invalid_argument("In a forest, the number of trees must be smaller than the number of vertices."); }
    size_t num_edges { num_vertices - num_trees };

    std::random_device rd;
    std::mt19937 gen(rd());

    adj_list<type> g{};
    for (auto v{0uz}; v < num_trees; v++) { g.add_vertex(v); }
    for (auto v{num_trees}; v <= num_edges; v++) {
        std::uniform_int_distribution<> dis(0, v - 1);
        g.add_vertex(v);
        g.add_edge(dis(gen), v);
        }
    return g;
}

adj_list<graph_type::undirected> generate_uniform_spanning_tree_ab(const adj_list<graph_type::undirected>& g);
adj_list<graph_type::undirected> generate_uniform_spanning_tree_wilson(const adj_list<graph_type::undirected>& g);
adj_list<graph_type::directed> generate_random_dag(size_t num_vertices, size_t num_edges);
void up_down_walk(const adj_list<graph_type::undirected>& g, adj_list<graph_type::undirected>& spanning_tree);
}