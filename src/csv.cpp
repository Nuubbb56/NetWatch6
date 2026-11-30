#include "netwatch6/csv.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace netwatch6 {

std::vector<std::string> parseCsvRow(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool insideQuotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char current = line[i];
        if (insideQuotes) {
            if (current == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field.push_back('"');
                    ++i;
                } else {
                    insideQuotes = false;
                }
            } else {
                field.push_back(current);
            }
        } else if (current == ',') {
            fields.push_back(field);
            field.clear();
        } else if (current == '"') {
            if (!field.empty()) {
                throw std::runtime_error("Unerwartetes Anfuehrungszeichen in CSV-Zeile");
            }
            insideQuotes = true;
        } else if (current != '\r') {
            field.push_back(current);
        }
    }

    if (insideQuotes) {
        throw std::runtime_error("Nicht geschlossenes Anfuehrungszeichen in CSV-Zeile");
    }

    fields.push_back(field);
    if (!fields.empty() && fields.front().size() >= 3 &&
        static_cast<unsigned char>(fields.front()[0]) == 0xEF &&
        static_cast<unsigned char>(fields.front()[1]) == 0xBB &&
        static_cast<unsigned char>(fields.front()[2]) == 0xBF) {
        fields.front().erase(0, 3);
    }
    return fields;
}

std::string encodeCsvField(const std::string& value) {
    const bool requiresQuotes = value.find_first_of(",\"\r\n") != std::string::npos;
    if (!requiresQuotes) {
        return value;
    }

    std::string result{"\""};
    result.reserve(value.size() + 2);
    for (const char character : value) {
        if (character == '"') {
            result += "\"\"";
        } else {
            result.push_back(character);
        }
    }
    result.push_back('"');
    return result;
}

std::string trim(const std::string& value) {
    const auto isWhitespace = [](unsigned char character) { return std::isspace(character) != 0; };
    const auto begin = std::find_if_not(value.begin(), value.end(), isWhitespace);
    const auto end = std::find_if_not(value.rbegin(), value.rend(), isWhitespace).base();
    return begin < end ? std::string(begin, end) : std::string{};
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

bool parseBoolean(const std::string& value) {
    const std::string normalized = lowercase(trim(value));
    if (normalized == "true" || normalized == "1" || normalized == "yes" || normalized == "ja") {
        return true;
    }
    if (normalized == "false" || normalized == "0" || normalized == "no" || normalized == "nein") {
        return false;
    }
    throw std::runtime_error("Ungueltiger boolescher Wert: " + value);
}

} // namespace netwatch6
