#include <iostream>
#include <fstream>
#include <unordered_map>
#include <array>
#include <limits>
#include <string>

long long teil_1(const std::unordered_map<int, int>& count) {
    std::array<std::pair<int, int>, 3> top = {}; // We now iterate over the map and keep track of the top 3 elements

    for (const auto& entry : count) {
        if (entry.second > top[2].second) { // We check whether the number of entries is greater than our top 3; if so, we find the correct position


            int i = 2;

            while (i > 0 && entry.second > top[i - 1].second) {
                top[i] = top[i - 1];
                i--;
            }

            top[i] = entry;
        }// We don't know how to handle multiple IDs with the same count. but since no strategy is specified,
        // We assume this case does not occur. so we pick the first one

        }
    return static_cast<long long>(top[0].first) * top[1].first * top[2].first;// We cast it to long long in case there are very large IDs 

}

long long teil_2(const std::unordered_map<int, int>& count) { // Exactly the same, but with < swapped.
    std::array<std::pair<int, int>, 3> bottom = { };
    bottom.fill(std::pair<int, int>(0, std::numeric_limits<int>::max()));// The only change; otherwise, nothing would be smaller than the default count of 0
    for (const auto& entry : count) {
        if (entry.second < bottom[2].second) {


            int i = 2;

            while (i > 0 && entry.second < bottom[i - 1].second) {
                bottom[i] = bottom[i - 1];
                i--;
            }

            bottom[i] = entry;
        }
    }
    return static_cast<long long>(bottom[0].first) * bottom[1].first * bottom[2].first;

}

int main(int argc, char* argv[])
{
    const std::string pfad = (argc > 1) ? argv[1] : "input.txt";
    std::ifstream file(pfad);

    if (!file.is_open()) {// In case the file path was not specified
        std::cerr << "Datei konnte nicht ge�ffnet werden bitte datei einf�gen!\n";
        return 1;
    }

    std::unordered_map<int, int> count;// An unordered_map is perfect for this task because it finds entries very quickly using hashing

    int number;
    while (file >> number) {
        count[number]++;
    }




    std::cout << "die loesung von teil 1 ist " << teil_1(count) << '\n';
    std::cout << "die loesung von teil 2 ist " << teil_2(count)<< '\n';

}