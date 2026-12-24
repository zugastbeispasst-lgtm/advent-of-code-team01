#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

enum Direction {
    Up = 1 << 0,
    Right = 1 << 1,
    Down = 1 << 2,
    Left = 1 << 3
};

int connections(char tile) {
    switch (tile) {
        case '|':
            return Up | Down;
        case '-':
            return Left | Right;
        case 'F':
            return Down | Right;
        case '7':
            return Down | Left;
        case 'L':
            return Up | Right;
        case 'J':
            return Up | Left;
        default:
            return 0;
    }
}

bool fits(const std::vector<std::string>& board, int row, int col, char shape) {
    const int rowOffsets[] = {-1, 0, 1, 0};
    const int columnOffsets[] = {0, 1, 0, -1};
    const int directions[] = {Up, Right, Down, Left};
    const int opposites[] = {Down, Left, Up, Right};
    const int height = static_cast<int>(board.size());
    const int width = static_cast<int>(board[row].size());
    const int mask = connections(shape);

    for (int i = 0; i < 4; ++i) {
        const int nextRow = row + rowOffsets[i];
        const int nextColumn = col + columnOffsets[i];
        const bool connects = (mask & directions[i]) != 0;

        if (nextRow < 0 || nextRow >= height || nextColumn < 0 || nextColumn >= width) {
            if (connects) {
                return false;
            }
            continue;
        }

        const char neighbor = board[nextRow][nextColumn];
        if (neighbor == '.') {
            continue;
        }

        const bool connectsBack = (connections(neighbor) & opposites[i]) != 0;
        if (connects != connectsBack) {
            return false;
        }
    }

    return true;
}

bool repair(std::vector<std::string>& board) {
    const std::string shapes = "|-F7LJ";
    bool changed = false;

    for (int i = 0; i < static_cast<int>(board.size()); ++i) {
        for (int j = 0; j < static_cast<int>(board[i].size()); ++j) {
            if (board[i][j] != '.') {
                continue;
            }

            int options = 0;
            char match = '.';
            for (char shape : shapes) {
                if (fits(board, i, j, shape)) {
                    match = shape;
                    ++options;
                }
            }

            if (options == 1) {
                board[i][j] = match;
                changed = true;
            }
        }
    }

    return changed;
}

void printBoard(const std::vector<std::string>& board) {
    for (const auto& row : board) {
        std::cout << row << '\n';
    }
}

int printTime(char tile) {
    switch (tile) {
        case '|':
            return 2;
        case '-':
            return 3;
        case 'F':
            return 5;
        case '7':
            return 7;
        case 'L':
            return 11;
        case 'J':
            return 13;
        default:
            return 0;
    }
}

long long calculatePrintTime(const std::vector<std::string>& board) {
    long long total = 0;

    for (int row = 0; row < static_cast<int>(board.size()); ++row) {
        for (int column = 0; column < static_cast<int>(board[row].size()); ++column) {
            const long long positionFactor = 1 + row + 1000LL * column;
            total += printTime(board[row][column]) * positionFactor;
        }
    }

    return total;
}

bool canFormLoop(const std::vector<std::string>& board) {
    const int rowOffsets[] = {-1, 0, 1, 0};
    const int columnOffsets[] = {0, 1, 0, -1};
    const int directions[] = {Up, Right, Down, Left};
    const int opposites[] = {Down, Left, Up, Right};

    if (board.empty() || board.front().empty()) {
        return false;
    }

    const int height = static_cast<int>(board.size());
    const int width = static_cast<int>(board.front().size());
    std::vector<std::vector<bool>> visited(height, std::vector<bool>(width));

    int traceCount = 0;
    for (const auto& row : board) {
        for (char tile : row) {
            if (tile != '#') {
                ++traceCount;
            }
        }
    }

    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            if (visited[row][col] || connections(board[row][col]) == 0) {
                continue;
            }

            std::vector<std::pair<int, int>> pending{{row, col}};
            visited[row][col] = true;
            int componentSize = 0;
            bool closed = true;

            while (!pending.empty()) {
                const auto [r, c] = pending.back();
                pending.pop_back();
                ++componentSize;

                const int mask = connections(board[r][c]);
                for (int i = 0; i < 4; ++i) {
                    if ((mask & directions[i]) == 0) {
                        continue;
                    }

                    const int nextRow = r + rowOffsets[i];
                    const int nextCol = c + columnOffsets[i];
                    if (nextRow < 0 || nextRow >= height ||
                        nextCol < 0 || nextCol >= width) {
                        return false;
                    }

                    const char next = board[nextRow][nextCol];
                    if (next == '.') {
                        closed = false;
                        continue;
                    }

                    if ((connections(next) & opposites[i]) == 0) {
                        return false;
                    }

                    if (!visited[nextRow][nextCol]) {
                        visited[nextRow][nextCol] = true;
                        pending.emplace_back(nextRow, nextCol);
                    }
                }
            }

            if (closed && componentSize != traceCount) {
                return false;
            }
        }
    }

    return traceCount > 0;
}

bool solve(std::vector<std::string>& board) {
    while (repair(board));

    if (!canFormLoop(board)) {
        return false;
    }

    const std::string shapes = "|-F7LJ";
    int bestRow = -1;
    int bestCol = -1;
    std::string bestOptions;

    for (int i = 0; i < static_cast<int>(board.size()); ++i) {
        for (int j = 0; j < static_cast<int>(board[i].size()); ++j) {
            if (board[i][j] != '.') {
                continue;
            }

            std::string options;
            for (char shape : shapes) {
                if (fits(board, i, j, shape)) {
                    options += shape;
                }
            }

            if (options.empty()) {
                return false;
            }

            if (bestRow == -1 || options.size() < bestOptions.size()) {
                bestRow = i;
                bestCol = j;
                bestOptions = std::move(options);
            }
        }
    }

    if (bestRow == -1) {
        return true;
    }

    for (char shape : bestOptions) {
        auto candidate = board;
        candidate[bestRow][bestCol] = shape;

        if (solve(candidate)) {
            board = std::move(candidate);
            return true;
        }
    }

    return false;
}

int main(int argc, char* argv[]) {
    const std::string inputPath = argc > 1 ? argv[1] : "input.txt";
    std::ifstream input(inputPath);

    if (!input) {
        std::cerr << "Couldn't open input file \"" << inputPath << "\"" << std::endl;
        return 1;
    }

    std::vector<std::string> board;
    std::string line;

    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (!line.empty()) {
            board.push_back(line);
        }
    }
    while (repair(board));

    std::cout << "Part 1:" << std::endl
              << calculatePrintTime(board) << std::endl;

    if (!solve(board)) {
        std::cerr << "Board is not solvable\n";
        return 1;
    }

    std::cout << "Part 2:" << std::endl
              << calculatePrintTime(board) << std::endl;
}