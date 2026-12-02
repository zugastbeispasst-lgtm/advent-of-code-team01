#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <algorithm>

unsigned long long calculateDistance(const std::string& program) {
    const std::string colors = "roygbv";
    std::size_t current = 0;
    unsigned long long distance = 0;

    for (char instruction : program) {
        const std::size_t next = colors.find(instruction);
        std::size_t step = (next + colors.size() - current) % colors.size();
        if (step == 0) step = colors.size();
        distance += step;
        current = next;
    }
    return distance;
}

std::string rearrangeProgram(const std::string& program) {
    const std::string colors = "roygbv";
    std::unordered_map<char, int> remaining;
    
    for (char c : program) {
        remaining[c]++;
    }
    
    std::string rearranged;
    std::size_t current = 0;
    
    while (rearranged.size() < program.size()) {
        char bestColor = '\0';
        std::size_t bestDistance = 0;
        
        for (char color : colors) {
            if (remaining[color] > 0) {
                std::size_t colorIndex = colors.find(color);
                std::size_t distance = (colorIndex + colors.size() - current) % colors.size();
                if (distance == 0) distance = colors.size();
                
                if (distance > bestDistance) {
                    bestDistance = distance;
                    bestColor = color;
                }
            }
        }
        
        if (bestColor == '\0') break;
        
        rearranged += bestColor;
        remaining[bestColor]--;
        current = colors.find(bestColor);
    }
    
    return rearranged;
}

int main(int argc, char* argv[]) {
    const std::string inputPath = argc > 1 ? argv[1] : "input.txt";
    std::ifstream input(inputPath);
    if (!input) {
        std::cerr << "Datei konnte nicht geoeffnet werden: " << inputPath << '\n';
        return 1;
    }

    std::string program;
    if (!(input >> program)) {
        std::cerr << "Die Eingabedatei enthaelt keine Anweisungen.\n";
        return 1;
    }

    unsigned long long distance1 = calculateDistance(program);
    std::cout << "Teil 1 - Zurueckgelegte Strecke: " << distance1 << '\n';

    std::string rearranged = rearrangeProgram(program);
    unsigned long long distance2 = calculateDistance(rearranged);
    std::cout << "Teil 2 - Zurueckgelegte Strecke (umgeordnet): " << distance2 << '\n';

    return 0;
}
