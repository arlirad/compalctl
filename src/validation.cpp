#include "validation.hpp"

#include <algorithm>
#include <cctype>
#include <regex>
#include <sstream>

std::string uppercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return value;
}

bool valid_ipv4(const std::string& value) {
    std::istringstream input(value);
    std::string        part;
    int                count = 0;
    while (std::getline(input, part, '.')) {
        if (++count > 4 || part.empty() || part.size() > 3 ||
            !std::all_of(part.begin(), part.end(),
                         [](unsigned char c) { return std::isdigit(c); }))
            return false;
        if (std::stoi(part) > 255)
            return false;
    }
    return count == 4;
}

bool valid_mac(const std::string& value) {
    static const std::regex pattern("^[0-9A-Fa-f]{2}(:[0-9A-Fa-f]{2}){5}$");
    return std::regex_match(value, pattern);
}
