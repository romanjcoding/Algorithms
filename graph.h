#pragma once
#include <unordered_map>
#include <algorithm>
#include <vector>
#include <cstdint>
#include <ranges>
#include <set>
#include <random>
#include <cmath>
#include <tuple>
#include <span>
#include <string>

namespace graph {

using vertex = uint32_t;
enum class graph_type : uint8_t { directed, undirected };

template<graph_type _type, typename edge_data = std::monostate, typename vertex_data = std::monostate>
class adj_list {
public:
    struct neighbor {
        vertex dst;
        [[no_unique_address]] edge_data _data; // zero overhead when monostate
        bool operator==(vertex v)       const noexcept { return dst == v; }
        bool operator==(const neighbor& e)  const noexcept { return dst == e.dst; }
    };

    // vertex ops

    void add_vertex(vertex n, vertex_data data = {}) { 
        _data[n];
        if constexpr (!std::is_same_v<vertex_data, std::monostate>)
            _vdata.emplace(n, std::move(data));
    }
    void remove_vertex(vertex n) { 
        _data.erase(n); 
        if constexpr (!std::is_same_v<vertex_data, std::monostate>)
            _vdata.erase(n);
        for (auto& [_, neighbors] : _data)
            std::erase_if(neighbors, [n](const neighbor& nb){ return nb.dst == n; });
    }

    [[nodiscard]] vertex_data* get_vertex_data(vertex n) noexcept {
        if constexpr (std::is_same_v<vertex_data, std::monostate>) return nullptr;
        else {
            auto it = _vdata.find(n);
            return it != _vdata.end() ? &it->second : nullptr;
        }
    }
    [[nodiscard]] const vertex_data* get_vertex_data(vertex n) const noexcept {
        if constexpr (std::is_same_v<vertex_data, std::monostate>) return nullptr;
        else {
            auto it = _vdata.find(n);
            return it != _vdata.end() ? &it->second : nullptr;
        }
    }

    void set_vertex_data(vertex n, vertex_data data) {
        if constexpr (!std::is_same_v<vertex_data, std::monostate>) {
            if (!_data.contains(n)) throw std::invalid_argument("vertex missing");
            _vdata.insert_or_assign(n, std::move(data));
        }
    }

    // edge ops

    void add_edge_unsafe(vertex src, vertex dst, edge_data data = {}) { _data[src].push_back(neighbor{dst, data}); }
    void add_edge(vertex src, vertex dst, edge_data data = {}) {
        _add_directed(src, dst, data);
        if constexpr (_type == graph_type::undirected) { _add_directed(dst, src, data); }
    }

    void remove_edge_unsafe(vertex src, vertex dst) { std::erase(_data[src], dst); }
    void remove_edge(vertex src, vertex dst) {
        _remove_directed(src, dst);
        if constexpr (_type == graph_type::undirected) { _remove_directed(dst, src); }
    }

    [[nodiscard]] std::span<const neighbor> get_neighbors(vertex n) const noexcept {
        auto it { _data.find(n) };
        if (it == _data.end()) { return {}; }
        return it->second;
    }
    [[nodiscard]] auto get_vertices() const noexcept {
        return std::views::keys(_data);
    }
    [[nodiscard]] auto get_edges() const noexcept {
    return _data
        | std::views::transform([](const auto& kv) {
            const auto& [src, neighbors] = kv;
            return neighbors
                | std::views::transform([src](const neighbor& n) {
                    return std::tuple{src, n.dst, n._data};
                });
        })
        | std::views::join;
    }
    [[nodiscard]] auto get_edges_as_pairs() const noexcept {
    return _data
        | std::views::transform([](const auto& kv) {
            const auto& [src, neighbors] = kv;
            return neighbors
                | std::views::transform([src](const neighbor& n) {
                    return std::pair{src, n.dst};
                });
        })
        | std::views::join;
    }
    [[nodiscard]] bool has_vertex(vertex v) const {
        return _data.contains(v);
    }
    [[nodiscard]] graph_type kind() const noexcept { return _type; }
    [[nodiscard]] size_t num_edges() const noexcept {
        size_t count{};
        for (const auto& [_, neighbors] : _data) { count += neighbors.size(); }
        return count;
    }

private:
    std::unordered_map<vertex, std::vector<neighbor>> _data{};
    [[no_unique_address]]
    std::conditional_t<
        std::is_same_v<vertex_data, std::monostate>,
        std::monostate,
        std::unordered_map<vertex, vertex_data>> _vdata{};

    void _add_directed(vertex src, vertex dst, const edge_data& data) {
        if (!_data.contains(src) || !_data.contains(dst))
            throw std::invalid_argument("vertices missing");
        if (std::ranges::contains(_data[src], dst, &neighbor::dst))
            throw std::invalid_argument("edge already exists");
        add_edge_unsafe(src, dst, data);
    }
    void _remove_directed(vertex src, vertex dst) {
        if (!_data.contains(src) || !std::ranges::contains(_data[src], dst, &neighbor::dst))
            throw std::invalid_argument("edge does not exist");
        remove_edge_unsafe(src, dst);
    }

};

class adj_matrix {

};

} // namespace graph