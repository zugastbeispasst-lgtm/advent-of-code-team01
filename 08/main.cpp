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

        // Eingabe einlesen und das Passwort für Teil zwei berechnen.
        const ChallengeInput input = parseInput(in);
        const std::string password = solvePasswordPartTwo(input);
        std::cout << "Password: " << password << '\n';
    } catch (const std::exception& ex) {
        // Bei einem Fehler geben wir die Fehlermeldung aus.
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
