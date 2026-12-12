#include "solver.hpp"

#include <fstream>
#include <iostream>
#include <string>

// Wandelt den __int128-Accumulator wieder in einen normalen ausgebbaren String um.
std::string accumulatorToString(Accumulator value) {
    if (value == 0) {
        return "0";
    }

    bool negative = value < 0;
    if (negative) {
        value = -value;
    }
    std::string digits;
    while (value > 0) {
        digits.push_back(static_cast<char>('0' + value % 10));
        value /= 10;
    }
    if (negative) {
        digits.push_back('-');
    }
    return std::string(digits.rbegin(), digits.rend());
}

int main(int argc, char* argv[]) {
    try {
        // Standardmäßig wird die Eingabe dieser Challenge verwendet.
        const std::string inputPath =
            argc >= 2 ? argv[1] : "11/ch.txt";
        std::ifstream input(inputPath);
        if (!input) {
            throw std::runtime_error("Datei konnte nicht geoeffnet werden: " + inputPath);
        }

        const std::vector<Instruction> instructions = parseInstructions(input);
        // In Teil 1 startet der Accumulator mit dem gesuchten Objekt 2026.
        const Accumulator result = executeInstructions(instructions, 2026);
        std::cout << "Teil 1 - Speicherort: " << accumulatorToString(result) << '\n';

        // In Teil 2 werden alle Location-IDs gezählt, deren Ablauf im Accumulator 2026 ergibt.
        const Accumulator locationCount =
            countLocationIdsProducing(instructions, 2026);
        std::cout << "Teil 2 - Anzahl der Location-IDs: "
                  << accumulatorToString(locationCount) << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Fehler: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
