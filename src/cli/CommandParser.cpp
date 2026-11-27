#include "cli/CommandParser.hpp"

#include <cctype>
#include <sstream>

namespace minios::cli {
namespace {

std::string lowercase(std::string value)
{
    for (char& character : value) {
        character = static_cast<char>(
            std::tolower(static_cast<unsigned char>(character)));
    }
    return value;
}

} // namespace

ParsedCommand CommandParser::parse(const std::string& line) const
{
    std::istringstream input(line);
    ParsedCommand result;
    std::string token;

    if (!(input >> token)) {
        return result;
    }

    result.name = lowercase(token);
    while (input >> token) {
        result.arguments.push_back(token);
    }
    return result;
}

} // namespace minios::cli
