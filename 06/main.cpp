#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

std::string trim(const std::string& s) {
    const std::size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    const std::size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

using Graph = std::unordered_map<int, std::vector<int>>;

Graph parseGraph(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("Could not open input file: " + path);
    }

    std::unordered_map<int, std::unordered_set<int>> adj;
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty()) continue;

        const std::size_t dash = line.find('-');
        if (dash == std::string::npos) {
            throw std::runtime_error("Invalid line (missing '-'): " + line);
        }

        const int u = std::stoi(trim(line.substr(0, dash)));
        adj[u];

        std::stringstream ss(line.substr(dash + 1));
        std::string token;
        while (std::getline(ss, token, ',')) {
            token = trim(token);
            if (token.empty()) continue;
            const int v = std::stoi(token);
            adj[u].insert(v);
            adj[v].insert(u);
        }
    }

    Graph graph;
    graph.reserve(adj.size());
    for (const auto& [u, neighbors] : adj) {
        graph[u] = std::vector<int>(neighbors.begin(), neighbors.end());
    }
    return graph;
}

using Grid = std::vector<std::vector<int>>;

struct Point {
    long long x;
    long long y;
};

Grid reconstructGrid(const Graph& graph) {
    const std::size_t total = graph.size();
    if (total == 0) {
        throw std::runtime_error("Empty graph");
    }
    if (total == 1) {
        return {{graph.begin()->first}};
    }

    const std::size_t n = static_cast<std::size_t>(std::llround(std::sqrt(static_cast<double>(total))));
    if (n * n != total) {
        throw std::runtime_error("Node count is not a square: " + std::to_string(total));
    }

    std::vector<int> corners;
    for (const auto& [u, neighbors] : graph) {
        if (neighbors.size() == 2) {
            corners.push_back(u);
        }
    }
    if (corners.size() != 4) {
        throw std::runtime_error("Expected 4 corner nodes (degree 2), found " + std::to_string(corners.size()));
    }

    Grid grid(n, std::vector<int>(n, -1));
    std::unordered_set<int> visited;
    visited.reserve(total);

    auto place = [&](std::size_t r, std::size_t c, int id) {
        grid[r][c] = id;
        visited.insert(id);
    };

    // Start at one corner as (0, 0) and walk along the top boundary to the next corner.
    place(0, 0, corners[0]);
    int curr = graph.at(corners[0])[0];
    int prev = corners[0];
    for (std::size_t c = 1; c < n; ++c) {
        place(0, c, curr);
        if (c + 1 == n) {
            if (graph.at(curr).size() != 2) {
                throw std::runtime_error("Expected corner at (0, N-1)");
            }
            break;
        }
        int next = -1;
        for (int nb : graph.at(curr)) {
            if (nb != prev && graph.at(nb).size() <= 3 && !visited.count(nb)) {
                next = nb;
                break;
            }
        }
        if (next == -1) {
            throw std::runtime_error("Failed to trace top boundary");
        }
        prev = curr;
        curr = next;
    }

    // Reconstruct each subsequent row using already-placed neighbors above and to the left.
    for (std::size_t r = 1; r < n; ++r) {
        int first = -1;
        for (int nb : graph.at(grid[r - 1][0])) {
            if (!visited.count(nb)) {
                first = nb;
                break;
            }
        }
        if (first == -1) {
            throw std::runtime_error("Failed to find start of row " + std::to_string(r));
        }
        place(r, 0, first);

        for (std::size_t c = 1; c < n; ++c) {
            const auto& upNeighbors = graph.at(grid[r - 1][c]);
            const auto& leftNeighbors = graph.at(grid[r][c - 1]);
            int found = -1;
            for (int nb : upNeighbors) {
                if (!visited.count(nb) &&
                    std::find(leftNeighbors.begin(), leftNeighbors.end(), nb) != leftNeighbors.end()) {
                    found = nb;
                    break;
                }
            }
            if (found == -1) {
                throw std::runtime_error("Failed to place cell (" + std::to_string(r) + ", " + std::to_string(c) + ")");
            }
            place(r, c, found);
        }
    }

    return grid;
}

int findMiddleLight(const Grid& grid) {
    const std::size_t n = grid.size();
    if (n % 2 == 0) {
        throw std::runtime_error("Grid size N is even; no unique middle light: " + std::to_string(n));
    }
    return grid[n / 2][n / 2];
}

Point transformPoint(long long r, long long c, int sym) {
    if (sym & 4) {
        c = -c;
    }
    switch (sym & 3) {
        case 0: return {r, c};
        case 1: return {c, -r};
        case 2: return {-r, -c};
        default: return {-c, r};
    }
}

Point findAlignedCoordinates(
    const Grid& grid,
    int id1, Point target1,
    int id2, Point target2,
    int id3, Point target3,
    int queryId
) {
    std::unordered_map<int, Point> pos;
    pos.reserve(grid.size() * grid.size());
    for (std::size_t r = 0; r < grid.size(); ++r) {
        for (std::size_t c = 0; c < grid[r].size(); ++c) {
            pos[grid[r][c]] = {static_cast<long long>(r), static_cast<long long>(c)};
        }
    }

    auto requirePos = [&](int id) -> Point {
        const auto it = pos.find(id);
        if (it == pos.end()) {
            throw std::runtime_error("Light ID not found in grid: " + std::to_string(id));
        }
        return it->second;
    };

    const Point p1 = requirePos(id1);
    const Point p2 = requirePos(id2);
    const Point p3 = requirePos(id3);
    const Point pq = requirePos(queryId);

    for (int sym = 0; sym < 8; ++sym) {
        const Point t1 = transformPoint(p1.x, p1.y, sym);
        const long long tx = target1.x - t1.x;
        const long long ty = target1.y - t1.y;

        const Point t2 = transformPoint(p2.x, p2.y, sym);
        const Point t3 = transformPoint(p3.x, p3.y, sym);
        if (t2.x + tx == target2.x && t2.y + ty == target2.y &&
            t3.x + tx == target3.x && t3.y + ty == target3.y) {
            const Point tq = transformPoint(pq.x, pq.y, sym);
            return {tq.x + tx, tq.y + ty};
        }
    }

    throw std::runtime_error("No valid grid orientation matches the reference coordinates");
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        const std::string inputPath = argc >= 2 ? argv[1] : "06/input.txt";
        const Graph graph = parseGraph(inputPath);
        const Grid grid = reconstructGrid(graph);
        const int middle = findMiddleLight(grid);
        const Point coords = findAlignedCoordinates(
            grid,
            1, {47, 30},
            2, {29, 59},
            3, {56, 35},
            2026
        );
        std::cout << "Part 1: " << middle << '\n';
        std::cout << "Part 2: " << coords.x << ',' << coords.y << '\n';
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
