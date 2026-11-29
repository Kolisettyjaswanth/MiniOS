#include "cli/Shell.hpp"

#include <cstddef>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

int failures = 0;

void expect(bool condition, const std::string& description)
{
    if (!condition) {
        std::cerr << "FAIL: " << description << '\n';
        ++failures;
    }
}

bool contains(const std::string& text, const std::string& fragment)
{
    return text.find(fragment) != std::string::npos;
}

std::size_t countOccurrences(const std::string& text, const std::string& fragment)
{
    std::size_t count = 0;
    std::size_t position = 0;
    while ((position = text.find(fragment, position)) != std::string::npos) {
        ++count;
        position += fragment.size();
    }
    return count;
}

void testStartupHelpAndVersion()
{
    std::istringstream input("help\nversion\nexit\n");
    std::ostringstream output;
    std::ostringstream error;
    minios::cli::Shell shell(input, output, error);
    const int status = shell.run();

    expect(status == 0, "normal exit returns success");
    expect(contains(output.str(), "MiniOS [Version 0.1.0]"), "startup banner is displayed");
    expect(contains(output.str(), "Educational Operating System Simulator"),
           "simulator description is displayed");
    expect(contains(output.str(), "MiniOS:\\>"), "consistent prompt is displayed");
    expect(contains(output.str(), "Available commands:"), "help displays command list");
    expect(contains(output.str(), "  linux      Linux and system calls"),
           "help documents supported commands");
    expect(contains(output.str(), "MiniOS Version 0.1.0"), "version displays current version");
    expect(contains(output.str(), "Exiting MiniOS."), "exit prints graceful termination message");
    expect(error.str().empty(), "valid session produces no errors");
}

void testPlaceholdersAndPromptReturn()
{
    const std::vector<std::pair<std::string, std::string>> cases{
        {"cpu", "CPU Scheduling\nThis module will be implemented in Phase 3."},
        {"memory", "Memory Management\nThis module will be implemented in Phase 4."},
        {"paging", "Paging and Page Replacement\nThis module will be implemented in Phase 5."},
        {"thread", "Threads and Synchronization\nThis module will be implemented in Phase 6."},
        {"deadlock", "Deadlock Management\nThis module will be implemented in Phase 7."},
        {"fs", "Virtual Filesystem\nThis module will be implemented in Phase 8."},
        {"disk", "Disk Scheduling\nThis module will be implemented in Phase 9."},
        {"linux", "Linux and System Calls\nThis module will be implemented in Phase 10."},
    };
    std::ostringstream session;
    for (const auto& item : cases) {
        session << item.first << '\n';
    }
    session << "exit\n";

    std::istringstream input(session.str());
    std::ostringstream output;
    std::ostringstream error;
    minios::cli::Shell shell(input, output, error);
    expect(shell.run() == 0, "module placeholder session exits successfully");
    for (const auto& item : cases) {
        expect(contains(output.str(), item.second), item.first + " shows its future phase placeholder");
    }
    expect(countOccurrences(output.str(), "MiniOS:\\>") == cases.size() + 1,
           "prompt returns after every placeholder command");
    expect(error.str().empty(), "module placeholders produce no errors");
}

void testProcessCommands()
{
    std::istringstream input(
        "process create P1 0 10 2\n"
        "process create P2 0 5 1\n"
        "process dispatch 1\nprocess running\nprocess context\n"
        "process block\nprocess wake 1\nprocess dispatch\nprocess preempt\n"
        "process terminate 2\nprocess list\nprocess queues\n"
        "process create Bad 0 18446744073709551616 1\n"
        "process info nope\nprocess info 999\nprocess reset\nprocess list\nexit\n");
    std::ostringstream output;
    std::ostringstream error;
    minios::cli::Shell shell(input, output, error);
    expect(shell.run() == 0, "process command session exits successfully");
    expect(contains(output.str(), "Created PID 1 (P1) in Ready state."),
           "process command creates a process");
    expect(contains(output.str(), "Dispatched PID 1; simulated context restored"),
           "process dispatch reports context restoration");
    expect(contains(output.str(), "PID 1 context saved; state is Waiting."),
           "block saves the running simulated context");
    expect(contains(output.str(), "PID: ") == false,
           "no info output is produced for an invalid lookup");
    expect(contains(output.str(), "Process table is empty."),
           "reset empties persistent shell process state");
    expect(contains(error.str(), "must be non-negative integers in range"),
           "numeric overflow is reported gracefully");
    expect(contains(error.str(), "PID must be a non-negative integer in range"),
           "invalid PID text is reported gracefully");
    expect(contains(error.str(), "unknown PID 999"), "unknown PID is reported gracefully");
}

void testErrorsAndRecovery()
{
    std::istringstream input("\n \t\nUNKNOWN\nunknown\nprocess create\n42\n!@#\nVersion\nexit extra\nversion\nversion\nexit\n");
    std::ostringstream output;
    std::ostringstream error;
    minios::cli::Shell shell(input, output, error);
    expect(shell.run() == 0, "invalid input does not prevent a later normal exit");
    expect(contains(error.str(), "'unknown' is not recognized as a MiniOS command."),
           "unknown command is reported in normalized form");
    expect(countOccurrences(error.str(), "'unknown' is not recognized") == 2,
           "repeated invalid commands each produce an error and continue");
    expect(contains(error.str(), "usage: process create NAME ARRIVAL BURST PRIORITY"),
           "missing process creation arguments are rejected with syntax guidance");
    expect(contains(error.str(), "'42' is not recognized as a MiniOS command."),
           "numeric input is treated as an unknown command");
    expect(contains(error.str(), "'!@#' is not recognized as a MiniOS command."),
           "special-character input is treated as an unknown command");
    expect(contains(error.str(), "command 'exit' does not accept arguments."),
           "exit arguments are rejected without terminating the shell");
    expect(contains(output.str(), "MiniOS Version 0.1.0"),
           "valid command still runs after invalid input");
    expect(countOccurrences(output.str(), "MiniOS Version 0.1.0") == 3,
           "mixed-case and repeated valid commands are all dispatched");
}

void testClearScreenAndArguments()
{
    std::istringstream plainInput("cls\nversion extra\nhelp extra\ncls extra\nexit\n");
    std::ostringstream plainOutput;
    std::ostringstream plainError;
    minios::cli::Shell plainShell(plainInput, plainOutput, plainError, false);
    expect(plainShell.run() == 0, "redirected-output clear-screen session exits successfully");
    expect(contains(plainOutput.str(), "clear screen is available"),
           "non-terminal clear does not emit terminal control codes");
    expect(plainOutput.str().find('\033') == std::string::npos,
           "redirected output contains no ANSI escape sequence");
    expect(contains(plainError.str(), "command 'version' does not accept arguments."),
           "version arguments are rejected");
    expect(contains(plainError.str(), "command 'help' does not accept arguments."),
           "help arguments are rejected");
    expect(contains(plainError.str(), "command 'cls' does not accept arguments."),
           "cls arguments are rejected");

    std::istringstream ansiInput("cls\nexit\n");
    std::ostringstream ansiOutput;
    std::ostringstream ansiError;
    minios::cli::Shell ansiShell(ansiInput, ansiOutput, ansiError, true);
    expect(ansiShell.run() == 0, "ANSI clear-screen session exits successfully");
    expect(contains(ansiOutput.str(), "\033[2J\033[H"),
           "interactive clear emits the ANSI clear and home sequence");
}

void testEofAndStreamFailure()
{
    std::istringstream emptyInput("");
    std::ostringstream emptyOutput;
    std::ostringstream emptyError;
    minios::cli::Shell emptyShell(emptyInput, emptyOutput, emptyError);
    expect(emptyShell.run() == 0, "EOF before a command is a successful termination");
    expect(emptyError.str().empty(), "normal EOF is not reported as an input error");

    std::istringstream afterCommands("version\nhelp\n");
    std::ostringstream afterOutput;
    std::ostringstream afterError;
    minios::cli::Shell afterShell(afterCommands, afterOutput, afterError);
    expect(afterShell.run() == 0, "EOF after multiple commands is successful");
    expect(contains(afterOutput.str(), "MiniOS Version 0.1.0"),
           "commands are handled before EOF");

    std::istringstream failedInput("");
    failedInput.setstate(std::ios::badbit);
    std::ostringstream failedOutput;
    std::ostringstream failedError;
    minios::cli::Shell failedShell(failedInput, failedOutput, failedError);
    expect(failedShell.run() == 1, "unexpected input failure returns failure status");
    expect(contains(failedError.str(), "input stream failed unexpectedly"),
           "unexpected input failure is distinguished from EOF");

    std::istringstream failStateInput("");
    failStateInput.setstate(std::ios::failbit);
    std::ostringstream failStateOutput;
    std::ostringstream failStateError;
    minios::cli::Shell failStateShell(failStateInput, failStateOutput, failStateError);
    expect(failStateShell.run() == 1,
           "non-EOF failbit input failure returns failure status");
    expect(contains(failStateError.str(), "input stream failed unexpectedly"),
           "non-EOF failbit is not mistaken for normal EOF");
}

} // namespace

int main()
{
    testStartupHelpAndVersion();
    testPlaceholdersAndPromptReturn();
    testProcessCommands();
    testErrorsAndRecovery();
    testClearScreenAndArguments();
    testEofAndStreamFailure();
    if (failures != 0) {
        std::cerr << failures << " shell test(s) failed.\n";
        return 1;
    }
    std::cout << "All shell tests passed.\n";
    return 0;
}
