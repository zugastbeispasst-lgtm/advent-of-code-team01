#include <algorithm>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <queue>
#include <string>
#include <utility>
#include <vector>

using Position = std::pair<long long, long long>;
using Step = std::pair<long long, Position>;
using Graph = std::map<Position, std::vector<Step>>;

struct Room {
    long long size;
    Graph paths;
};

void connect(Graph& graph, Position a, Position b, long long distance) {
    graph[a].push_back({distance, b});
    graph[b].push_back({distance, a});
}

Room findPaths(const Graph& graph, long long size) {
    Room room{size, {}};
    auto isDoor = [size](Position position) {
        const auto [x, y] = position;
        return x == 0 || y == 0 || x == size - 1 || y == size - 1;
    };

    for (const auto& [start, edges] : graph) {
        if (!isDoor(start)) continue;

        std::map<Position, long long> distances;
        std::priority_queue<Step, std::vector<Step>, std::greater<Step>> queue;
        distances[start] = 0;
        queue.push({0, start});

        while (!queue.empty()) {
            const auto [distance, current] = queue.top();
            queue.pop();
            if (distance != distances[current]) continue;

            if (start < current && isDoor(current)) connect(room.paths, start, current, distance);

            for (const auto& [steps, next] : graph.at(current)) {
                if (!distances.count(next) || distance + steps < distances[next]) {
                    distances[next] = distance + steps;
                    queue.push({distance + steps, next});
                }
            }
        }
    }
    return room;
}

Room mundaneRoom(const std::vector<std::string>& grid) {
    Graph graph;
    const int size = grid.size();
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            if (grid[y][x] != '.') continue;
            if (x + 1 < size && grid[y][x + 1] == '.') connect(graph, {x, y}, {x + 1, y}, 1);
            if (y + 1 < size && grid[y + 1][x] == '.') connect(graph, {x, y}, {x, y + 1}, 1);
        }
    }
    return findPaths(graph, size);
}

Room recursiveRoom(const std::vector<std::string>& grid, const std::map<char, Room>& rooms) {
    Graph graph;
    const int size = grid.size();
    const long long width = rooms.at(grid[0][0]).size;

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const Room& room = rooms.at(grid[y][x]);
            auto offset = [x, y, width](Position position) -> Position {
                return {x * width + position.first, y * width + position.second};
            };

            for (const auto& [door, paths] : room.paths) {
                for (const auto& [distance, next] : paths) {
                    if (door < next) connect(graph, offset(door), offset(next), distance);
                }
            }
        }
    }

    for (const auto& [door, paths] : graph) {
        const auto [x, y] = door;
        if ((x + 1) % width == 0 && graph.count({x + 1, y})) {
            connect(graph, door, {x + 1, y}, 1);
        }
        if ((y + 1) % width == 0 && graph.count({x, y + 1})) {
            connect(graph, door, {x, y + 1}, 1);
        }
    }
    return findPaths(graph, size * width);
}

int main(int argc, char* argv[]) {
    const std::string inputPath = argc > 1 ? argv[1] : "input.txt";
    std::ifstream input(inputPath);

    if (!input) {
        std::cerr << "Couldn't open input file \"" << inputPath << "\"" << std::endl;
        return 1;
    }

    std::map<char, std::vector<std::string>> layouts;
    std::map<char, Room> rooms;
    std::string line;
    while (std::getline(input, line)) {
        if (line.substr(0, 6) != "Room \"") continue;
        const char name = line.at(6);
        auto readGrid = [&input]() {
            std::vector<std::string> grid;
            std::string row;
            while (input >> row) {
                grid.push_back(row);
                if (grid.size() == grid.front().size()) break;
            }
            return grid;
        };

        layouts[name] = readGrid();
        rooms[name] = mundaneRoom(readGrid());
    }

    if (!rooms.count('T')) {
        std::cerr << "Couldn't find room T\n";
        return 1;
    }

    for (int i = 0; i < 8; ++i) {
        std::map<char, Room> expanded;
        for (const auto& [name, grid] : layouts) {
            expanded[name] = recursiveRoom(grid, rooms);
        }
        rooms = std::move(expanded);
    }

    const Room workshop = recursiveRoom(layouts.at('T'), rooms);
    long long shortest = -1;
    for (const auto& [door, paths] : workshop.paths) {
        if (door.first != 0) {
            continue;
        }
        for (const auto& [distance, next] : paths) {
            if (next.first == workshop.size - 1 && (shortest == -1 || distance < shortest)) {
                shortest = distance;
            }
        }
    }
    std::cout << "Part One: " << shortest << '\n';
}
