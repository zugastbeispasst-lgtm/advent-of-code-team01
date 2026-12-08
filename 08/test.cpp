#include "solver.hpp"

#include <cassert>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

// Wir prüfen die einzelnen Schritte und das Passwort aus dem Beispiel.
void testExampleStepsAndPassword() {
    assert(extendToLength("abcde", 6) == "abcdea");
    assert(extendToLength("abcde", 8) == "abcdeacb");
    assert(extendToLength("abcde", 11) == "abcdeacbedc");
    assert(extendToLength("abcde", 15) == "abcdeacbedccaed");
    assert(extendToLength("abcde", 67) ==
           "abcdeacbedccaedebcaecdebcaaccdebcdeaccdebbedeaccdeacbedeaccdceacbedeacc");

    const ChallengeInput example{"abcde", 60, 8};
    assert(solvePassword(example) == "dceacbed");
}

void testNoExtensionNeeded() {
    const ChallengeInput input{"abcdef", 2, 3};
    assert(solvePassword(input) == "bcd");
}

void testZeroLengthPassword() {
    const ChallengeInput input{"abcde", 1, 0};
    assert(solvePassword(input) == "");
}

// Für viele Positionen vergleichen wir die Berechnung mit dem erzeugten String.
void testCalculatedPasswordsMatchGeneration() {
    for (const std::string& seed : {"ab", "abcde", "vnjqwtdb"}) {
        const std::string extended = extendToLength(seed, 10007);
        for (std::size_t start = 1; start <= 10000; ++start) {
            const ChallengeInput input{seed, start, 8};
            assert(solvePassword(input) == extended.substr(start - 1, 8));
        }
    }
}

// Hier prüfen wir das Beispiel aus Teil zwei mit dem großen Versatz.
void testPartTwo() {
    assert(solvePasswordPartTwo({"abcde", 60, 8}) == "edebcaac");
}

// Hier testen wir große Positionen, einen kurzen Seed und mögliche Überläufe.
void testPositionBoundaries() {
    const std::size_t max = std::numeric_limits<std::size_t>::max();
    assert(solvePassword({"aa", max, 1}) == "a");
    assert(solvePassword({"a", 2, 1}) == "a");
    bool threw = false;
    try {
        solvePassword({"a", 3, 1});
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);

    threw = false;
    try {
        solvePassword({"ab", max, 2});
    } catch (const std::overflow_error&) {
        threw = true;
    }
    assert(threw);

    threw = false;
    try {
        solvePasswordPartTwo({"ab", max, 1});
    } catch (const std::overflow_error&) {
        threw = true;
    }
    assert(threw);
}

// Die Werte sollen auch mit zusätzlichen Leerzeichen richtig eingelesen werden.
void testParsing() {
    std::istringstream ss(
        "  Seed:   abcde  \n"
        "\n"
        "Password start: 60\n"
        "Password length: 8\n");
    const ChallengeInput parsed = parseInput(ss);
    assert(parsed.seed == "abcde");
    assert(parsed.passwordStart == 60);
    assert(parsed.passwordLength == 8);
    assert(solvePassword(parsed) == "dceacbed");
}

// Bei ungültigen oder fehlenden Werten erwarten wir einen Fehler.
void testInvalidInputs() {
    {
        std::istringstream ss("Seed: \nPassword start: 1\nPassword length: 1\n");
        bool threw = false;
        try {
            parseInput(ss);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
    {
        std::istringstream ss("Seed: abc\nPassword start: 0\nPassword length: 1\n");
        bool threw = false;
        try {
            parseInput(ss);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
    {
        std::istringstream ss("Seed: abc\nPassword start: 1\n");
        bool threw = false;
        try {
            parseInput(ss);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
}

}  // namespace

int main() {
    testExampleStepsAndPassword();
    testNoExtensionNeeded();
    testZeroLengthPassword();
    testCalculatedPasswordsMatchGeneration();
    testPartTwo();
    testPositionBoundaries();
    testParsing();
    testInvalidInputs();
    std::cout << "All tests passed.\n";
    return 0;
}
