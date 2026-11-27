#include "cli/Shell.hpp"

#include <array>
#include <cstddef>
#include <iostream>
#include <string>

namespace minios::cli {
namespace {

struct CommandDescription {
    const char* name;
    const char* description;
};

constexpr std::array<CommandDescription, 13> commands{{
    {"help", "Display available commands"},
    {"cls", "Clear the screen"},
    {"version", "Display MiniOS version"},
    {"process", "Process management"},
    {"cpu", "CPU scheduling"},
    {"memory", "Memory management"},
    {"paging", "Paging and page replacement"},
    {"thread", "Threads and synchronization"},
    {"deadlock", "Deadlock management"},
    {"fs", "Virtual filesystem"},
    {"disk", "Disk scheduling"},
    {"linux", "Linux and system calls"},
    {"exit", "Exit MiniOS"},
}};

struct ModulePlaceholder {
    const char* command;
    const char* title;
    const char* phase;
};

constexpr std::array<ModulePlaceholder, 9> modules{{
    {"process", "Process Management", "Phase 2"},
    {"cpu", "CPU Scheduling", "Phase 3"},
    {"memory", "Memory Management", "Phase 4"},
    {"paging", "Paging and Page Replacement", "Phase 5"},
    {"thread", "Threads and Synchronization", "Phase 6"},
    {"deadlock", "Deadlock Management", "Phase 7"},
    {"fs", "Virtual Filesystem", "Phase 8"},
    {"disk", "Disk Scheduling", "Phase 9"},
    {"linux", "Linux and System Calls", "Phase 10"},
}};

} // namespace

Shell::Shell(std::istream& input, std::ostream& output, std::ostream& error,
             bool terminalSupportsAnsi)
    : input_(input), output_(output), error_(error),
      terminalSupportsAnsi_(terminalSupportsAnsi)
{
}

int Shell::run()
{
    output_ << "MiniOS [Version 0.1.0]\n"
            << "Educational Operating System Simulator\n\n"
            << "Type 'help' for available commands.\n\n";

    std::string line;
    while (true) {
        printPrompt();
        if (!std::getline(input_, line)) {
            if (!input_.eof()) {
                error_ << "MiniOS: input stream failed unexpectedly.\n";
                return 1;
            }
            output_ << "\n";
            return 0;
        }

        const ParsedCommand command = parser_.parse(line);
        if (command.name.empty()) {
            continue;
        }
        if (!execute(command)) {
            return 0;
        }
    }
}

bool Shell::execute(const ParsedCommand& command)
{
    bool recognized = false;
    for (const CommandDescription& known : commands) {
        if (command.name == known.name) {
            recognized = true;
            break;
        }
    }
    if (!recognized) {
        error_ << "'" << command.name << "' is not recognized as a MiniOS command.\n";
        return true;
    }
    if (!command.arguments.empty()) {
        error_ << "MiniOS: command '" << command.name
               << "' does not accept arguments.\n";
        return true;
    }

    if (command.name == "exit") {
        output_ << "Exiting MiniOS.\n";
        return false;
    }
    if (command.name == "help") {
        printHelp();
        return true;
    }
    if (command.name == "version") {
        output_ << "MiniOS Version 0.1.0\n";
        return true;
    }
    if (command.name == "cls") {
        if (terminalSupportsAnsi_) {
            output_ << "\033[2J\033[H";
        } else {
            output_ << "MiniOS: clear screen is available in an interactive ANSI terminal.\n";
        }
        return true;
    }

    for (const ModulePlaceholder& module : modules) {
        if (command.name == module.command) {
            output_ << module.title << "\n"
                    << "This module will be implemented in " << module.phase
                    << ".\n";
            return true;
        }
    }

    return true;
}

void Shell::printHelp()
{
    output_ << "Available commands:\n\n";
    for (const CommandDescription& command : commands) {
        output_ << "  " << command.name;
        const std::string name(command.name);
        for (std::size_t padding = name.size(); padding < 11; ++padding) {
            output_ << ' ';
        }
        output_ << command.description << '\n';
    }
}

void Shell::printPrompt()
{
    output_ << "MiniOS:\\>" << std::flush;
}

} // namespace minios::cli
