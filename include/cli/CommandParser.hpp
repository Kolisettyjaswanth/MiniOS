#ifndef MINIOS_CLI_COMMAND_PARSER_HPP
#define MINIOS_CLI_COMMAND_PARSER_HPP

#include <string>
#include <vector>

namespace minios::cli {

struct ParsedCommand {
    std::string name;
    std::vector<std::string> arguments;
};

class CommandParser {
public:
    ParsedCommand parse(const std::string& line) const;
};

} // namespace minios::cli

#endif // MINIOS_CLI_COMMAND_PARSER_HPP
