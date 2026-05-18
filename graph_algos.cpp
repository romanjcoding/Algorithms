#include "graph_algos.h"
#include "graph.h"
#include <vector>
#include <bitset>

namespace graph {

    void explore (
        adj_list<graph_type::undirected, std::monostate, dfs_data>& g, 
        vertex v,
        size_t& clock
    ) {
        auto* vd {g.get_vertex_data(v)};
        vd->pre = clock++;
        for (const auto nbh : g.get_neighbors(v)) {
            auto* nbh_data {g.get_vertex_data(nbh.dst)};
            if (nbh_data->pre == 0 && nbh_data->post == 0) {          
                explore(g, nbh.dst, clock);
            }
        }
        vd->post = clock;
    }

    adj_list<graph_type::undirected, std::monostate, dfs_data> dfs (const adj_list<graph_type::undirected>& g) {
        adj_list<graph_type::undirected, std::monostate, dfs_data> dfs_graph;
        for (const auto v : g.get_vertices()) { 
            dfs_graph.add_vertex(v); 
            dfs_graph.set_vertex_data(v, {0uz, 0uz});
        }
        for (const auto& [src, dst, _] : g.get_edges()) { dfs_graph.add_edge(src, dst); }

        size_t clock{1};
        for (const auto v : g.get_vertices()) {
            if (dfs_graph.get_vertex_data(v)->pre == 0) {
                explore(dfs_graph, v, clock);
            }
        }
        return dfs_graph;
    }


} // namespace graph