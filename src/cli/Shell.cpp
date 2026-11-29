#include "cli/Shell.hpp"

#include <array>
#include <charconv>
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

constexpr std::array<ModulePlaceholder, 8> modules{{
    {"cpu", "CPU Scheduling", "Phase 3"},
    {"memory", "Memory Management", "Phase 4"},
    {"paging", "Paging and Page Replacement", "Phase 5"},
    {"thread", "Threads and Synchronization", "Phase 6"},
    {"deadlock", "Deadlock Management", "Phase 7"},
    {"fs", "Virtual Filesystem", "Phase 8"},
    {"disk", "Disk Scheduling", "Phase 9"},
    {"linux", "Linux and System Calls", "Phase 10"},
}};

bool parseUnsigned(const std::string& text, std::uint64_t& value)
{
    if (text.empty()) return false;
    const char* first = text.data();
    const char* last = first + text.size();
    const auto result = std::from_chars(first, last, value);
    return result.ec == std::errc{} && result.ptr == last;
}

bool exactCount(const std::vector<std::string>& arguments, std::size_t expected,
                std::ostream& error, const std::string& syntax)
{
    if (arguments.size() == expected) return true;
    error << "Process error: usage: " << syntax << '\n';
    return false;
}

bool parsePid(const std::vector<std::string>& arguments, std::size_t index,
              process::Pid& pid, std::ostream& error)
{
    if (!parseUnsigned(arguments[index], pid)) {
        error << "Process error: PID must be a non-negative integer in range.\n";
        return false;
    }
    return true;
}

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
    if (command.name == "process") {
        executeProcess(command.arguments);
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

bool Shell::executeProcess(const std::vector<std::string>& args)
{
    using process::Pid;
    using process::Process;
    std::string detail;
    if (args.empty() || args[0] == "help") {
        if (args.size() > 1) {
            error_ << "Process error: usage: process help\n";
        } else {
            printProcessHelp();
        }
        return true;
    }

    if (args[0] == "create") {
        if (!exactCount(args, 5, error_, "process create NAME ARRIVAL BURST PRIORITY")) return true;
        std::uint64_t arrival = 0;
        std::uint64_t burst = 0;
        std::uint64_t priority = 0;
        if (!parseUnsigned(args[2], arrival) || !parseUnsigned(args[3], burst) ||
            !parseUnsigned(args[4], priority)) {
            error_ << "Process error: arrival, burst, and priority must be non-negative integers in range.\n";
            return true;
        }
        Pid pid = 0;
        if (!processManager_.create(args[1], arrival, burst, priority, pid, detail)) {
            error_ << "Process error: " << detail << ".\n";
            return true;
        }
        output_ << "Created PID " << pid << " (" << args[1] << ") in Ready state.\n";
        return true;
    }

    if (args[0] == "list") {
        if (args.size() != 1) { error_ << "Process error: usage: process list\n"; return true; }
        if (processManager_.processes().empty()) { output_ << "Process table is empty.\n"; return true; }
        output_ << "PID  NAME  STATE       ARRIVAL  BURST  REMAINING  PRIORITY\n";
        for (const auto& entry : processManager_.processes()) {
            const Process& p = entry.second;
            output_ << p.pid << "    " << p.name << "    " << process::stateName(p.state)
                    << "    " << p.arrivalTime << "       " << p.burstTime << "      "
                    << p.remainingBurstTime << "          " << p.priority << '\n';
        }
        return true;
    }

    if (args[0] == "info") {
        if (!exactCount(args, 2, error_, "process info PID")) return true;
        Pid pid = 0;
        if (!parsePid(args, 1, pid, error_)) return true;
        const Process* p = processManager_.find(pid);
        if (p == nullptr) { error_ << "Process error: unknown PID " << pid << ".\n"; return true; }
        output_ << "PID: " << p->pid << "\nName: " << p->name << "\nState: " << process::stateName(p->state)
                << "\nArrival time: " << p->arrivalTime << "\nCPU burst: " << p->burstTime
                << "\nRemaining burst: " << p->remainingBurstTime << "\nPriority: " << p->priority
                << "\nProgram counter: " << p->context.programCounter << "\nRegisters:";
        for (std::size_t i = 0; i < p->context.registers.size(); ++i)
            output_ << " R" << i << '=' << p->context.registers[i];
        output_ << '\n';
        return true;
    }

    if (args[0] == "dispatch") {
        if (args.size() > 2) { error_ << "Process error: usage: process dispatch [PID]\n"; return true; }
        bool ok = false;
        if (args.size() == 1) ok = processManager_.dispatchNext(detail);
        else { Pid pid = 0; if (!parsePid(args, 1, pid, error_)) return true; ok = processManager_.dispatch(pid, detail); }
        if (!ok) error_ << "Process error: " << detail << ".\n";
        else output_ << "Dispatched PID " << processManager_.running()->pid
                     << "; simulated context restored (PC="
                     << processManager_.running()->context.programCounter << ").\n";
        return true;
    }

    if (args[0] == "preempt" || args[0] == "block") {
        if (args.size() != 1) { error_ << "Process error: usage: process " << args[0] << "\n"; return true; }
        const Process* p = processManager_.running();
        const Pid pid = p == nullptr ? 0 : p->pid;
        const bool ok = args[0] == "preempt" ? processManager_.preempt(detail) : processManager_.block(detail);
        if (!ok) error_ << "Process error: " << detail << ".\n";
        else output_ << "PID " << pid << " context saved; state is "
                     << (args[0] == "preempt" ? "Ready" : "Waiting") << ".\n";
        return true;
    }

    if (args[0] == "wake" || args[0] == "terminate") {
        const std::string usage = "process " + args[0] + " PID";
        if (!exactCount(args, 2, error_, usage)) return true;
        Pid pid = 0;
        if (!parsePid(args, 1, pid, error_)) return true;
        const bool ok = args[0] == "wake" ? processManager_.wake(pid, detail) : processManager_.terminate(pid, detail);
        if (!ok) error_ << "Process error: " << detail << ".\n";
        else output_ << "PID " << pid << " is now "
                     << process::stateName(processManager_.find(pid)->state) << ".\n";
        return true;
    }

    if (args[0] == "queues") {
        if (args.size() != 1) { error_ << "Process error: usage: process queues\n"; return true; }
        output_ << "Ready queue:";
        if (processManager_.readyQueue().empty()) output_ << " (empty)";
        for (Pid pid : processManager_.readyQueue()) output_ << ' ' << pid;
        output_ << "\nWaiting queue:";
        if (processManager_.waitingQueue().empty()) output_ << " (empty)";
        for (Pid pid : processManager_.waitingQueue()) output_ << ' ' << pid;
        output_ << '\n';
        return true;
    }

    if (args[0] == "running") {
        if (args.size() != 1) { error_ << "Process error: usage: process running\n"; return true; }
        const Process* p = processManager_.running();
        if (p == nullptr) output_ << "No process is running.\n";
        else output_ << "Running PID " << p->pid << " (" << p->name << ").\n";
        return true;
    }

    if (args[0] == "context") {
        if (args.size() != 1) { error_ << "Process error: usage: process context\n"; return true; }
        const Process* p = processManager_.running();
        if (p == nullptr) output_ << "No process is running; saved contexts remain in their PCBs.\n";
        else {
            output_ << "Simulated context for PID " << p->pid << ": PC=" << p->context.programCounter;
            for (std::size_t i = 0; i < p->context.registers.size(); ++i)
                output_ << " R" << i << '=' << p->context.registers[i];
            output_ << "\nThese are educational values, not host CPU registers.\n";
        }
        return true;
    }

    if (args[0] == "reset") {
        if (args.size() != 1) { error_ << "Process error: usage: process reset\n"; return true; }
        processManager_.reset();
        output_ << "Process simulation reset; process table and queues are empty, next PID is 1.\n";
        return true;
    }

    error_ << "Process error: unknown subcommand '" << args[0] << "'. Use 'process help'.\n";
    return true;
}

void Shell::printProcessHelp()
{
    output_ << "Process Management (deterministic single-CPU simulation)\n"
            << "  process help\n"
            << "  process create NAME ARRIVAL BURST PRIORITY\n"
            << "  process list | info PID | dispatch [PID] | preempt | block | wake PID\n"
            << "  process terminate PID | queues | running | context | reset\n"
            << "Arrival time is metadata; no simulated clock or CPU time advances.\n";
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
