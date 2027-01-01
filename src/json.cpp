#include "json.hpp"

std::string json_quote(const std::string& value) {
    std::string result = "\"";

    for (const unsigned char character : value) {
        switch (character) {
        case '\"':
            result += "\\\"";

            break;
        case '\\':
            result += "\\\\";

            break;
        case '\b':
            result += "\\b";

            break;
        case '\f':
            result += "\\f";

            break;
        case '\n':
            result += "\\n";

            break;
        case '\r':
            result += "\\r";

            break;
        case '\t':
            result += "\\t";

            break;
        default:
            if (character < 0x20)
                result += "\\u00" + "0123456789abcdef"[character >> 4] +
                          "0123456789abcdef"[character & 0xf];
            else
                result += static_cast<char>(character);
        }
    }

    return result + '"';
}
