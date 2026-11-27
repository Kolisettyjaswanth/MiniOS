#include "cli/CommandParser.hpp"

#include <iostream>
#include <string>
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

void testParsing()
{
    const minios::cli::CommandParser parser;
    auto parsed = parser.parse("  PrOcEsS   Create  ");
    expect(parsed.name == "process", "command name is trimmed and lowercased");
    expect(parsed.arguments == std::vector<std::string>{"Create"},
           "argument case is preserved");

    parsed = parser.parse("\tCPU\t roundrobin\t  ");
    expect(parsed.name == "cpu", "tabs separate command tokens");
    expect(parsed.arguments == std::vector<std::string>{"roundrobin"},
           "tab-separated argument is extracted");

    parsed = parser.parse("\t  \n");
    expect(parsed.name.empty(), "whitespace-only input has no command");
    expect(parsed.arguments.empty(), "whitespace-only input has no arguments");

    parsed = parser.parse("");
    expect(parsed.name.empty(), "empty input has no command");

    parsed = parser.parse("version");
    expect(parsed.name == "version" && parsed.arguments.empty(),
           "single command parses without arguments");

    parsed = parser.parse("paging fifo 42 !@#");
    expect(parsed.name == "paging", "numeric and special input keeps its command token");
    expect(parsed.arguments == std::vector<std::string>({"fifo", "42", "!@#"}),
           "multiple arguments and special characters are preserved as tokens");

    const std::string longLine(8192, 'x');
    parsed = parser.parse(longLine);
    expect(parsed.name == longLine, "long command lines are parsed without truncation");
}

} // namespace

int main()
{
    testParsing();
    if (failures != 0) {
        std::cerr << failures << " command parser test(s) failed.\n";
        return 1;
    }
    std::cout << "All command parser tests passed.\n";
    return 0;
}
