#include <charconv>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Number = unsigned long long;

enum class Type { append, multiply, divide, replace, octal, backspace };

struct Button {
    Type type;
    std::string first;
    std::string second;
    Number operand = 0;
};

Number parseNumber(const std::string& text) {
    if (text.empty()) throw std::invalid_argument("Leere Zahl");
    for (unsigned char c : text) {
        if (!std::isdigit(c)) throw std::invalid_argument("Ungueltige Zahl: " + text);
    }
    Number value = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec == std::errc::result_out_of_range) {
        throw std::overflow_error("Zahl ist zu gross: " + text);
    }
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) {
        throw std::invalid_argument("Ungueltige Zahl: " + text);
    }
    return value;
}

Button parseButton(const std::string& token) {
    if (token.size() < 3 || token.front() != '[' || token.back() != ']') {
        throw std::invalid_argument("Ungueltiger Knopf: " + token);
    }
    const std::string body = token.substr(1, token.size() - 2);
    if (body == "oct") return {Type::octal, "", ""};
    if (body == "bksp") return {Type::backspace, "", ""};

    if (body.front() == '*' || body.front() == '/') {
        const Number operand = parseNumber(body.substr(1));
        if (body.front() == '/' && operand == 0) {
            throw std::invalid_argument("Division durch null: " + token);
        }
        return {body.front() == '*' ? Type::multiply : Type::divide, "", "", operand};
    }

    const std::size_t arrow = body.find("->");
    if (arrow != std::string::npos) {
        const std::string first = body.substr(0, arrow);
        const std::string second = body.substr(arrow + 2);
        parseNumber(first);
        parseNumber(second);
        return {Type::replace, first, second};
    }

    parseNumber(body);
    return {Type::append, body, ""};
}

Number displayResult(const std::string& digits, Number previous, bool limited) {
    if (limited) {
        const std::size_t first = digits.find_first_not_of('0');
        if (first == std::string::npos) return 0;
        if (digits.size() - first > 4) return previous;
    }
    return parseNumber(digits);
}

Number press(Number value, const Button& button, bool limited = false) {
    switch (button.type) {
        case Type::append:
            return displayResult((value == 0 ? "" : std::to_string(value)) + button.first,
                                 value, limited);
        case Type::multiply:
            if (limited && value != 0 && button.operand > 9999 / value) return value;
            if (button.operand != 0 && value > std::numeric_limits<Number>::max() / button.operand) {
                throw std::overflow_error("Multiplikation ist zu gross");
            }
            return value * button.operand;
        case Type::divide:
            return value / button.operand;
        case Type::replace: {
            const std::string digits = std::to_string(value);
            std::string result;
            for (std::size_t i = 0; i < digits.size();) {
                if (digits.compare(i, button.first.size(), button.first) == 0) {
                    result += button.second;
                    i += button.first.size();
                } else {
                    result += digits[i++];
                }
            }
            return displayResult(result, value, limited);
        }
        case Type::octal: {
            std::ostringstream digits;
            digits << std::oct << value;
            return displayResult(digits.str(), value, limited);
        }
        case Type::backspace:
            return value / 10;
    }
    throw std::logic_error("Unbekannter Knopf");
}

Number sumValues(const std::set<Number>& values) {
    Number sum = 0;
    for (Number value : values) {
        if (value > std::numeric_limits<Number>::max() - sum) {
            throw std::overflow_error("Summe ist zu gross");
        }
        sum += value;
    }
    return sum;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Aufruf: " << argv[0] << " <Eingabedatei>\n";
        return 1;
    }
    std::ifstream input(argv[1]);
    if (!input) {
        std::cerr << "Datei konnte nicht geoeffnet werden: " << argv[1] << '\n';
        return 1;
    }

    try {
        std::vector<Button> buttons;
        std::string token;
        while (input >> token) buttons.push_back(parseButton(token));
        if (input.bad() || !input.eof()) throw std::runtime_error("Fehler beim Lesen der Eingabe");
        if (buttons.empty()) throw std::invalid_argument("Keine Knoepfe angegeben");

        std::set<Number> reachable{0};
        std::set<Number> current{0};
        for (int presses = 0; presses < 3; ++presses) {
            std::set<Number> next;
            for (Number value : current) {
                for (const Button& button : buttons) {
                    const Number result = press(value, button);
                    if (reachable.insert(result).second) next.insert(result);
                }
            }
            current = std::move(next);
        }

        std::cout << "Teil 1 - Summe: " << sumValues(reachable) << '\n';

        reachable = {0};
        std::vector<Number> queue{0};
        for (std::size_t i = 0; i < queue.size(); ++i) {
            for (const Button& button : buttons) {
                const Number result = press(queue[i], button, true);
                if (reachable.insert(result).second) queue.push_back(result);
            }
        }
        std::cout << "Teil 2 - Summe: " << sumValues(reachable) << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Fehler: " << error.what() << '\n';
        return 1;
    }
}
