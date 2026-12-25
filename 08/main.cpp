#include "solver.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char* argv[]) {
    try {
        // Falls kein Dateipfad angegeben wird, nehmen wir die Eingabe aus 08/input.txt.
        const std::string inputPath =
            (argc >= 2 && !std::string(argv[1]).empty()) ? argv[1] : "08/input.txt";

        std::ifstream in(inputPath);
        if (!in) {
            throw std::runtime_error("Could not open input file: " + inputPath);
        }

        // Eingabe einlesen.
        const ChallengeInput input = parseInput(in);

        // Teil eins: Das Passwort steht direkt an den vorgegebenen Positionen.
        const std::string passwordPartOne = solvePassword(input);
        std::cout << "Part 1 - Password: " << passwordPartOne << '\n';

        // Teil zwei: Hier kommt der vorgegebene Versatz zur Startposition dazu.
        const std::string passwordPartTwo = solvePasswordPartTwo(input);
        std::cout << "Part 2 - Password: " << passwordPartTwo << '\n';
    } catch (const std::exception& ex) {
        // Bei einem Fehler geben wir die Fehlermeldung aus.
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
