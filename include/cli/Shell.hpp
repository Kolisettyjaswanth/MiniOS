#ifndef MINIOS_CLI_SHELL_HPP
#define MINIOS_CLI_SHELL_HPP

#include "cli/CommandParser.hpp"
#include "process/ProcessManager.hpp"

#include <iosfwd>
#include <vector>

namespace minios::cli {

class Shell {
public:
    Shell(std::istream& input, std::ostream& output, std::ostream& error,
          bool terminalSupportsAnsi = false);

    int run();

private:
    bool execute(const ParsedCommand& command);
    bool executeProcess(const std::vector<std::string>& arguments);
    void printProcessHelp();
    void printHelp();
    void printPrompt();

    std::istream& input_;
    std::ostream& output_;
    std::ostream& error_;
    bool terminalSupportsAnsi_;
    CommandParser parser_;
    process::ProcessManager processManager_;
};

} // namespace minios::cli

#endif // MINIOS_CLI_SHELL_HPP
