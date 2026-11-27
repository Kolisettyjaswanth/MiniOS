#include <iostream>
#include <cstdlib>
#include <string>

#include "cli/Shell.hpp"

#if defined(__unix__) || defined(__APPLE__)
#include <cstdio>
#include <unistd.h>
#endif

int main()
{
    bool terminalSupportsAnsi = false;
#if defined(__unix__) || defined(__APPLE__)
    const char* terminal = std::getenv("TERM");
    terminalSupportsAnsi = isatty(fileno(stdout)) != 0 && terminal != nullptr &&
        terminal[0] != '\0' && std::string(terminal) != "dumb";
#endif

    minios::cli::Shell shell(std::cin, std::cout, std::cerr, terminalSupportsAnsi);
    return shell.run();
}
