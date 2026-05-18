#pragma once
#include "graph.h"
#include <cstdint>

namespace graph {

    struct dfs_data {
        size_t pre{};
        size_t post{};
    };

    adj_list<graph_type::undirected, std::monostate, dfs_data> dfs (const adj_list<graph_type::undirected>& g);
}