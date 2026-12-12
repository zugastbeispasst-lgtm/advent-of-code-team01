#ifndef ADVENT_OF_CODE_TEAM01_11_SOLVER_HPP
#define ADVENT_OF_CODE_TEAM01_11_SOLVER_HPP

#include <algorithm>
#include <istream>
#include <stdexcept>
#include <string>
#include <vector>

using Accumulator = __int128;

// Die beiden möglichen Befehlsarten der Warehouse-Software.
enum class Operation { Add, Subtract };

// Mögliche Bedingungen für das bedingte Ausführen einer Anweisung.
enum class Comparison { LessThan, GreaterThan };

struct Instruction {
    Operation operation;
    long long operand;
    bool conditional = false;
    Comparison comparison = Comparison::LessThan;
    long long threshold = 0;
};

// Jeder Bereich enthält die möglichen Location-IDs und die affine Formel,
// mit der der Accumulator aus der Location-ID berechnet wird.
struct AccumulatorSegment {
    __int128 inputLow;
    __int128 inputHigh;
    __int128 accumulatorSlope;
    __int128 accumulatorOffset;
};

constexpr __int128 NEGATIVE_INFINITY = -((__int128)1 << 120);
constexpr __int128 POSITIVE_INFINITY = ((__int128)1 << 120);

__int128 max128(__int128 left, __int128 right) {
    return left > right ? left : right;
}

__int128 min128(__int128 left, __int128 right) {
    return left < right ? left : right;
}

// Entfernt Leerzeichen am Rand und wandelt den Wert in eine vorzeichenbehaftete Zahl um.
long long parseLongLong(const std::string& text) {
    const size_t start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        throw std::invalid_argument("Leere Zahl");
    }
    const size_t end = text.find_last_not_of(" \t\r\n");
    const std::string trimmed = text.substr(start, end - start + 1);

    try {
        size_t index = 0;
        const long long value = std::stoll(trimmed, &index);
        if (index != trimmed.size()) {
            throw std::invalid_argument("Ungueltige Zahl: " + trimmed);
        }
        return value;
    } catch (const std::invalid_argument&) {
        throw std::invalid_argument("Ungueltige Zahl: " + trimmed);
    }
}

std::vector<Instruction> parseInstructions(std::istream& input) {
    std::vector<Instruction> instructions;
    std::vector<std::string> lines;
    std::string line;

    // Zuerst lesen wir alle Zeilen ein, damit der Text vor "Input:" übersprungen werden kann.
    while (std::getline(input, line)) {
        lines.push_back(line);
    }

    // In der Aufgabenbeschreibung steht "Input:"; falls nur die Eingabe übergeben wird,
    // beginnt die erste Anweisung direkt in der ersten Zeile.
    size_t firstInstructionLine = 0;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].find("Input:") == 0) {
            firstInstructionLine = i + 1;
            break;
        }
    }

    bool inputMarkerFound = firstInstructionLine != 0;
    if (!inputMarkerFound) {
        firstInstructionLine = 0;
    }

    for (size_t i = firstInstructionLine; i < lines.size(); ++i) {
        line = lines[i];
        if (line.rfind("acc =", 0) != 0) {
            continue;
        }

        Instruction instruction{};

        // Addition und Subtraktion werden anhand ihrer unterschiedlichen Textform unterschieden.
        const std::string addMarker = "acc = acc + ";
        const std::string subtractMarker = "acc = ";
        if (line.rfind(addMarker, 0) == 0) {
            instruction.operation = Operation::Add;
            const size_t start = addMarker.size();
            size_t end = line.find(" if ", start);
            if (end == std::string::npos) {
                end = line.size();
            }
            instruction.operand = parseLongLong(line.substr(start, end - start));
        } else if (line.rfind(subtractMarker, 0) == 0) {
            instruction.operation = Operation::Subtract;
            const size_t start = subtractMarker.size();
            const size_t minus = line.find(" - acc", start);
            if (minus == std::string::npos) {
                throw std::invalid_argument("Ungueltige Anweisung: " + line);
            }
            instruction.operand = parseLongLong(line.substr(start, minus - start));
        } else {
            throw std::invalid_argument("Ungueltige Anweisung: " + line);
        }

        // Eine optional angehängte Bedingung wird separat eingelesen und gespeichert.
        const size_t conditional = line.find(" if ");
        if (conditional != std::string::npos) {
            instruction.conditional = true;
            const std::string condition = line.substr(conditional + 4);
            if (condition.rfind("acc < ", 0) == 0) {
                instruction.comparison = Comparison::LessThan;
                instruction.threshold = parseLongLong(condition.substr(6));
            } else if (condition.rfind("acc > ", 0) == 0) {
                instruction.comparison = Comparison::GreaterThan;
                instruction.threshold = parseLongLong(condition.substr(6));
            } else {
                throw std::invalid_argument("Ungueltige Bedingung: " + line);
            }
        }

        instructions.push_back(instruction);
    }

    if (instructions.empty()) {
        throw std::invalid_argument("Keine Anweisungen gefunden");
    }
    return instructions;
}

Accumulator executeInstructions(
    const std::vector<Instruction>& instructions,
    Accumulator initialAccumulator
) {
    Accumulator accumulator = initialAccumulator;

    // Die Anweisungen werden genau in der Reihenfolge ihres Auftretens ausgeführt.
    for (const Instruction& instruction : instructions) {
        // Bei einer Bedingung wird die Anweisung übersprungen, wenn der Accumulator
        // die Vergleichsregel nicht erfüllt.
        if (instruction.conditional) {
            if (instruction.comparison == Comparison::LessThan &&
                !(accumulator < instruction.threshold)) {
                continue;
            }
            if (instruction.comparison == Comparison::GreaterThan &&
                !(accumulator > instruction.threshold)) {
                continue;
            }
        }

        if (instruction.operation == Operation::Add) {
            accumulator += instruction.operand;
        } else {
            accumulator = static_cast<Accumulator>(instruction.operand) - accumulator;
        }
    }
    return accumulator;
}

__int128 countLocationIdsProducing(
    const std::vector<Instruction>& instructions,
    Accumulator target
) {
    // Rückwärts wird der Zielwert durch alle Anweisungen geschickt.
    // Jeder Bereich enthält mögliche Accumulator-Werte vor der aktuellen Anweisung.
    std::vector<AccumulatorSegment> segments{
        {target, target, 1, 0}
    };

    for (auto instructionIt = instructions.rbegin();
         instructionIt != instructions.rend();
         ++instructionIt) {
        const Instruction& instruction = *instructionIt;
        std::vector<AccumulatorSegment> nextSegments;

        for (AccumulatorSegment segment : segments) {
            if (instruction.conditional) {
                // Bedingung falsch: Der Accumulator bleibt unverändert.
                __int128 falseLow = segment.inputLow;
                __int128 falseHigh = segment.inputHigh;
                if (instruction.comparison == Comparison::LessThan) {
                    falseLow = max128(falseLow,
                                      static_cast<__int128>(instruction.threshold));
                } else {
                    falseHigh = min128(falseHigh,
                                       static_cast<__int128>(instruction.threshold));
                }
                if (falseLow <= falseHigh) {
                    nextSegments.push_back({falseLow, falseHigh, 1, 0});
            }

                // Bedingung wahr: Die Operation wird zurückgerechnet.
                __int128 trueLow;
                __int128 trueHigh;
                if (instruction.operation == Operation::Add) {
                    trueLow = segment.inputLow - instruction.operand;
                    trueHigh = segment.inputHigh - instruction.operand;
                } else {
                    trueLow = static_cast<__int128>(instruction.operand)
                              - segment.inputHigh;
                    trueHigh = static_cast<__int128>(instruction.operand)
                              - segment.inputLow;
                }

                if (instruction.comparison == Comparison::LessThan) {
                    trueHigh = min128(trueHigh,
                                      static_cast<__int128>(instruction.threshold) - 1);
                } else {
                    trueLow = max128(trueLow,
                                     static_cast<__int128>(instruction.threshold) + 1);
                }
                if (trueLow <= trueHigh) {
                    nextSegments.push_back({trueLow, trueHigh, 1, 0});
                }
            } else {
                __int128 low;
                __int128 high;
                if (instruction.operation == Operation::Add) {
                    low = segment.inputLow - instruction.operand;
                    high = segment.inputHigh - instruction.operand;
                } else {
                    low = static_cast<__int128>(instruction.operand)
                          - segment.inputHigh;
                    high = static_cast<__int128>(instruction.operand)
                          - segment.inputLow;
                }
                if (low <= high) {
                    nextSegments.push_back({low, high, 1, 0});
                }
            }
        }

        // Bereiche werden sortiert und zusammengeführt, damit die Suche kompakt bleibt.
        std::sort(nextSegments.begin(), nextSegments.end(),
                  [](const AccumulatorSegment& left, const AccumulatorSegment& right) {
                      return left.inputLow < right.inputLow;
                  });

        std::vector<AccumulatorSegment> merged;
        for (const AccumulatorSegment& segment : nextSegments) {
            if (merged.empty() ||
                segment.inputLow > merged.back().inputHigh + 1) {
                merged.push_back(segment);
            } else {
                merged.back().inputHigh =
                    max128(merged.back().inputHigh, segment.inputHigh);
            }
        }
        segments = std::move(merged);
    }

    // Nach allen Rückwärtsschritten enthalten die Bereiche genau die Location-IDs.
    __int128 count = 0;
    for (const AccumulatorSegment& segment : segments) {
        count += segment.inputHigh - segment.inputLow + 1;
    }

    return count;
}

#endif
