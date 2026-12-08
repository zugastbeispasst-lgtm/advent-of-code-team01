#pragma once

#include <algorithm>
#include <cctype>
#include <istream>
#include <limits>
#include <stdexcept>
#include <string>

struct ChallengeInput {
    std::string seed;
    // In der Aufgabe beginnt die Zählung bei 1.
    std::size_t passwordStart = 0;
    std::size_t passwordLength = 0;
};

inline std::string trim(const std::string& s) {
    const std::size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    const std::size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

inline ChallengeInput parseInput(std::istream& in) {
    // Wir lesen die drei Werte ein und prüfen, ob alle vorhanden sind.
    ChallengeInput input;
    bool hasSeed = false;
    bool hasStart = false;
    bool hasLength = false;

    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty()) continue;

        const std::size_t colon = line.find(':');
        if (colon == std::string::npos) {
            throw std::invalid_argument("Invalid line (missing ':'): " + line);
        }

        const std::string key = trim(line.substr(0, colon));
        const std::string value = trim(line.substr(colon + 1));

        if (key == "Seed") {
            input.seed = value;
            hasSeed = true;
        } else if (key == "Password start") {
            if (value.empty() || !std::all_of(value.begin(), value.end(), [](unsigned char c) { return std::isdigit(c); })) {
                throw std::invalid_argument("Invalid Password start: " + value);
            }
            input.passwordStart = std::stoull(value);
            hasStart = true;
        } else if (key == "Password length") {
            if (value.empty() || !std::all_of(value.begin(), value.end(), [](unsigned char c) { return std::isdigit(c); })) {
                throw std::invalid_argument("Invalid Password length: " + value);
            }
            input.passwordLength = std::stoull(value);
            hasLength = true;
        } else {
            throw std::invalid_argument("Unknown key: " + key);
        }
    }

    if (!hasSeed || !hasStart || !hasLength) {
        throw std::invalid_argument("Missing required input fields");
    }
    if (input.seed.empty()) {
        throw std::invalid_argument("Seed must not be empty");
    }
    if (input.passwordStart == 0) {
        throw std::invalid_argument("Password start must be >= 1");
    }

    return input;
}

inline std::string extendToLength(const std::string& seed, std::size_t targetLength) {
    if (seed.empty() && targetLength > 0) {
        throw std::invalid_argument("Seed must not be empty");
    }

    // Hier bauen wir den String wie in der Aufgabe beschrieben auf.
    // Im n-ten Schritt drehen wir n Zeichen ab Position n-1 um und hängen sie an.
    // Dadurch kann der String am Ende länger als targetLength sein.
    std::string s = seed;
    std::size_t step = 1;
    while (s.size() < targetLength) {
        const std::size_t pos = step - 1;
        if (pos + step > s.size()) {
            throw std::runtime_error("String too short for step " + std::to_string(step));
        }
        std::string chunk = s.substr(pos, step);
        std::reverse(chunk.begin(), chunk.end());
        s += chunk;
        ++step;
    }
    return s;
}

inline std::string solvePassword(const ChallengeInput& input) {
    if (input.seed.empty()) {
        throw std::invalid_argument("Seed must not be empty");
    }
    if (input.passwordStart == 0) {
        throw std::invalid_argument("Password start must be >= 1");
    }
    if (input.passwordLength == 0) {
        return "";
    }

    // Für den Zugriff auf Strings brauchen wir einen Index, der bei 0 beginnt.
    const std::size_t startIdx = input.passwordStart - 1;
    if (input.passwordLength - 1 > std::numeric_limits<std::size_t>::max() - input.passwordStart) {
        throw std::overflow_error("Password range exceeds the supported position");
    }

    std::string password;
    for (std::size_t i = 0; i < input.passwordLength; ++i) {
        std::size_t position = startIdx + i;
        if (input.seed.size() == 1 && position >= 2) {
            throw std::runtime_error("String too short for step 2");
        }

        // Statt den ganzen String zu erzeugen, verfolgen wir das Zeichen bis zum Seed zurück.
        while (position >= input.seed.size()) {
            const std::size_t offset = position - input.seed.size();
            std::size_t low = 1;
            std::size_t high = offset + 1;
            // Vor Schritt n wurden insgesamt n*(n-1)/2 Zeichen angehängt.
            // Mit binärer Suche finden wir den Schritt, zu dem die Position gehört.
            while (low < high) {
                const std::size_t difference = high - low;
                const std::size_t step = low + difference / 2 + difference % 2;
                std::size_t a = step;
                std::size_t b = step - 1;
                if (a % 2 == 0) {
                    a /= 2;
                } else {
                    b /= 2;
                }
                // Durch die Division müssen wir a*b nicht direkt berechnen und vermeiden einen Überlauf.
                if (b == 0 || a <= offset / b) {
                    low = step;
                } else {
                    high = step - 1;
                }
            }

            const std::size_t step = low;
            const std::size_t triangle = step % 2 == 0
                ? (step / 2) * (step - 1)
                : step * ((step - 1) / 2);
            const std::size_t indexInChunk = offset - triangle;
            // Der angehängte Block ist umgekehrt. Daher rechnen wir die Position zurück.
            position = (step - 1) + (step - 1 - indexInChunk);
        }
        password += input.seed[position];
    }
    return password;
}

inline std::string solvePasswordPartTwo(ChallengeInput input) {
    // Für Teil zwei kommt der vorgegebene Wert zur Startposition dazu.
    constexpr unsigned long long offset = 100000000000000ULL;
    if (input.passwordStart == 0) {
        throw std::invalid_argument("Password start must be >= 1");
    }
    if (offset > std::numeric_limits<std::size_t>::max() ||
        input.passwordStart > std::numeric_limits<std::size_t>::max() - offset) {
        throw std::overflow_error("Part two password start exceeds the supported position");
    }
    input.passwordStart += offset;
    return solvePassword(input);
}
