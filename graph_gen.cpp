#include "graph.h"
#include "graph_algos.h"
#include <random>
#include <set>
#include <cstdint>
#include <algorithm>
#include <ranges>
#include <unordered_set>

namespace graph {

template<graph_type type = graph_type::directed>
std::pair<vertex, vertex> random_walk(
    const adj_list<type>& graph, 
    const adj_list<type>& subgraph, 
    const vertex initial_vertex) {

    std::random_device rd;
    std::mt19937 gen(rd());

    vertex current_vertex  {initial_vertex};
    vertex previous_vertex {initial_vertex};

    auto subgraph_vertices {subgraph.get_vertices()};

    while (std::ranges::contains(subgraph_vertices, current_vertex)) {
        auto neighbors { graph.get_neighbors(current_vertex) };
        previous_vertex = current_vertex;
        std::uniform_int_distribution<size_t> dis(0, neighbors.size() - 1);
        current_vertex = neighbors[dis(gen)].dst;
    }
    return std::pair(previous_vertex, current_vertex);
}

template<graph_type type = graph_type::directed>
std::pair<std::unordered_map<vertex, vertex>, vertex> loop_erased_random_walk(
    const adj_list<type>& graph,
    const adj_list<type>& subgraph,
    const vertex initial_vertex) {

    std::random_device rd;
    std::mt19937 gen(rd());

    auto current_vertex  {initial_vertex};
    auto graph_vertices    {graph.get_vertices()};
    auto subgraph_vertices {subgraph.get_vertices()};

    std::unordered_map<vertex, vertex> loop_erased_path{}; // src, dst
    loop_erased_path.reserve(graph_vertices.size() - subgraph_vertices.size());

    while(!std::ranges::contains(subgraph_vertices, current_vertex)) {
        auto neighbors { graph.get_neighbors(current_vertex) };
        std::uniform_int_distribution<size_t> dis(0, neighbors.size() - 1);
        auto next_vertex {neighbors[dis(gen)].dst};

        // loop erasure
        if (next_vertex == initial_vertex || loop_erased_path.contains(next_vertex)) {
            vertex erase { next_vertex };
            while (erase != current_vertex) {
                vertex nxt { loop_erased_path[erase] };
                loop_erased_path.erase(erase);
                erase = nxt;
            }
            current_vertex = next_vertex;
        } else {
            loop_erased_path[current_vertex] = next_vertex;
            current_vertex = next_vertex;
        }
    }
    return std::pair(std::move(loop_erased_path), current_vertex);
}

adj_list<graph_type::undirected> generate_uniform_spanning_tree_ab(const adj_list<graph_type::undirected>& g) {

    std::random_device rd;
    std::mt19937 gen(rd());

    adj_list<graph_type::undirected> current_spanning_tree{};
    auto vertices {g.get_vertices()};

    vertex current_vertex{};
    std::ranges::sample(vertices, &current_vertex, 1, gen);
    current_spanning_tree.add_vertex(current_vertex);

    for (int unused : std::views::iota(1uz, vertices.size())) {
        static_cast<void>(unused);
        auto [prev, curr] { random_walk(g, current_spanning_tree, current_vertex) };
        current_spanning_tree.add_vertex(curr);
        current_spanning_tree.add_edge(prev, curr);
        current_vertex = curr;
    }
    return current_spanning_tree;
}

adj_list<graph_type::undirected> generate_uniform_spanning_tree_wilson(const adj_list<graph_type::undirected>& g) {

    std::random_device rd;
    std::mt19937 gen(rd());

    adj_list<graph_type::undirected> current_spanning_tree{};
    auto graph_vertices {g.get_vertices() | std::ranges::to<std::set>() };

    vertex seed_vertex{};
    std::ranges::sample(graph_vertices, &seed_vertex, 1, gen);
    current_spanning_tree.add_vertex(seed_vertex);

    while (current_spanning_tree.get_vertices().size() < graph_vertices.size()) {
        
        const auto spant_vertices { current_spanning_tree.get_vertices() | std::ranges::to<std::set>() };
        std::set<vertex> remaining;
        std::ranges::set_difference(
            graph_vertices, 
            spant_vertices, 
            std::inserter(remaining, remaining.begin())
        );

        vertex initial_vertex{};
        std::ranges::sample(remaining, &initial_vertex, 1, gen);

        const auto [loop_erased_path, final_vertex] { loop_erased_random_walk(g, current_spanning_tree, initial_vertex) };
        auto current_vertex = initial_vertex;

        // path re-construction
        current_spanning_tree.add_vertex(initial_vertex);
        while (current_vertex != final_vertex) {
            auto next_vertex { loop_erased_path.at(current_vertex) };
            current_spanning_tree.add_vertex(next_vertex);
            current_spanning_tree.add_edge(current_vertex, next_vertex);
            current_vertex = next_vertex;
        }
    }
    return current_spanning_tree;
}

void up_down_walk(const adj_list<graph_type::undirected>& g, adj_list<graph_type::undirected>& spanning_tree) {

    std::random_device rd;
    std::mt19937 gen(rd());

    auto graph_edges {g.get_edges_as_pairs() | std::ranges::to<std::vector>()};
    auto spant_edges {spanning_tree.get_edges_as_pairs() | std::ranges::to<std::vector>()};

    std::ranges::sort(graph_edges);
    std::ranges::sort(spant_edges);

    std::vector<std::pair<vertex, vertex>> non_tree_edges;
    std::ranges::set_difference(graph_edges, spant_edges, std::back_inserter(non_tree_edges));

    size_t num_edges {non_tree_edges.size()};

    auto dis {std::uniform_int_distribution<size_t>(0, num_edges - 1)};
    auto random_edge {non_tree_edges[dis(gen)]};
    spanning_tree.add_edge(random_edge.first, random_edge.second);


    // trace cycle created by adding random_edge
    std::unordered_map<vertex, vertex> parent;
    std::vector<vertex> stack {random_edge.first};
    parent[random_edge.first] = random_edge.first;

    while (!stack.empty()) {
        vertex cur {stack.back()};
        stack.pop_back();
        if (cur == random_edge.second) { break; }
        for (const auto& nbh : spanning_tree.get_neighbors(cur)) {
            if (!parent.contains(nbh.dst) && 
                !(cur == random_edge.first && nbh.dst == random_edge.second)) {
                parent[nbh.dst] = cur;
                stack.push_back(nbh.dst);
            }
        }
    }

    // reconstruct cycle edges
    std::vector<std::pair<vertex, vertex>> cycle_edges;
    vertex cur {random_edge.second};
    while (cur != random_edge.first) {
        vertex par {parent[cur]};
        cycle_edges.emplace_back(par, cur);
        cur = par;
    }
    cycle_edges.emplace_back(random_edge.first, random_edge.second);

    auto cycle_dis {std::uniform_int_distribution<size_t>(0, cycle_edges.size() - 1)};
    auto edge_to_remove {cycle_edges[cycle_dis(gen)]};
    spanning_tree.remove_edge(edge_to_remove.first, edge_to_remove.second);
}

} // namespace graph