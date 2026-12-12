#include "solver.hpp"

#include <cassert>
#include <iostream>
#include <sstream>

int main() {
    // Beispiel aus der Aufgabenstellung prüfen.
    std::istringstream example(
        "acc = acc + 48 if acc < 460\n"
        "acc = 1538 - acc\n"
        "acc = 2109 - acc if acc > 1055\n"
        "acc = acc + 513\n"
        "acc = acc + -8 if acc > 1554\n"
        "acc = 3937 - acc\n"
        "acc = 4773 - acc if acc > 2385\n"
        "acc = acc + 1 if acc > 2380\n"
        "acc = 4765 - acc if acc < 2382\n"
        "acc = acc + -1 if acc < 2384\n"
        "acc = 4769 - acc if acc < 2385\n"
        "acc = acc + -359\n");

    const std::vector<Instruction> instructions = parseInstructions(example);
    assert(instructions.size() == 12);
    assert(executeInstructions(instructions, 2026) == 3545);
    assert(countLocationIdsProducing(instructions, 2026) == 40);

    // Eine Bedingung darf erst dann greifen, wenn der Accumulator ihren Grenzwert erfüllt.
    std::istringstream conditional(
        "acc = acc + 10 if acc < 100\n"
        "acc = acc + 10 if acc < 100\n");
    const std::vector<Instruction> conditionalInstructions =
        parseInstructions(conditional);
    assert(executeInstructions(conditionalInstructions, 90) == 100);
    assert(executeInstructions(conditionalInstructions, 110) == 110);

    // Die bekannten Additions- und Subtraktionsschritte aus der Aufgabenbeschreibung prüfen.
    std::istringstream operations(
        "acc = acc + -3\n"
        "acc = 93 - acc\n");
    const std::vector<Instruction> operationInstructions =
        parseInstructions(operations);
    assert(executeInstructions(operationInstructions, 11) == 85);

    std::cout << "All tests passed.\n";
    return 0;
}
