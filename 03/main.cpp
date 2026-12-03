#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

struct Tree {
    int x;
    int y;
};

int countSquares(int cell, int row, const std::vector<std::vector<int>>& forest) {
    int squares = 0;
    for (size_t i = cell + 1; i < forest[row].size(); ++i) {
        int distance = forest[row][i] - forest[row][cell];
        if (static_cast<size_t>(row + distance) < forest.size()) {
            const std::vector<int>& targetRow = forest[row + distance];
            if (std::binary_search(targetRow.begin(), targetRow.end(), forest[row][cell]) &&
                std::binary_search(targetRow.begin(), targetRow.end(), forest[row][cell] + distance)) {
                squares++;
            }
        }
    }
    return squares;
}

int countAngledSquares(Tree a, Tree b, const std::vector<std::vector<int>>& forest) {
    int dx = b.x - a.x;
    int dy = b.y - a.y;

    auto validPosition = [&forest](Tree tree) {
        return tree.x >= 0 && tree.y >= 0 &&
               static_cast<std::size_t>(tree.y) < forest.size();
    };

    auto exists = [&forest](Tree tree) {
        const auto& row = forest[tree.y];
        return std::binary_search(row.begin(), row.end(), tree.x);
    };

    auto isFirst = [](Tree a, Tree b) {
        return a.y < b.y || (a.y == b.y && a.x < b.x);
    };

    const Tree c1{a.x - dy, a.y + dx};
    const Tree d1{b.x - dy, b.y + dx};

    const Tree c2{a.x + dy, a.y - dx};
    const Tree d2{b.x + dy, b.y - dx};

    int squares = 0;
    if (validPosition(c1) && validPosition(d1)) {
        if (exists(c1) && exists(d1)) {
            if (isFirst(a, c1) && isFirst(a, d1) && isFirst(b, c1)) {
                ++squares;
            }
        }
    }

    if (validPosition(c2) && validPosition(d2)) {
        if (exists(c2) && exists(d2)) {
            if (isFirst(a, c2) && isFirst(a, d2) && isFirst(b, c2)) {
                ++squares;
            }
        }
    }

    return squares;
}

int main(int argc, char* argv[]) {
    const std::string inputPath = argc > 1 ? argv[1] : "input.txt";
    std::ifstream input(inputPath);

    if (!input) {
        std::cerr << "Couldn't open input file \"" << inputPath << "\"" << std::endl;
        return 1;
    }

    std::vector<std::vector<int>> forest;
    std::vector<Tree> trees;
    std::string line;
    int y = 0;
    while (std::getline(input, line)) {
        forest.emplace_back();
        for (std::size_t x = 0; x < line.size(); ++x) {
            if (line[x] == '#') {
                const int column = static_cast<int>(x);
                forest.back().push_back(column);
                trees.push_back({column, y});
            }
        }
        ++y;
    }

    int squares = 0;
    for (size_t row = 0; row < forest.size(); ++row) {
        int rowTrees = forest[row].size();
        if (rowTrees > 1) {
            for (int cell = 0; cell < rowTrees; ++cell) {
                squares += countSquares(cell, row, forest);
            }
        }
    }
    std::cout << "Part One: " << squares << '\n';

    int angledSquares = 0;
    for (std::size_t i = 0; i < trees.size(); ++i) {
        for (std::size_t j = i + 1; j < trees.size(); ++j) {
            angledSquares += countAngledSquares(trees[i], trees[j], forest);
        }
    }
    std::cout << "Part Two: " << angledSquares << '\n';
}