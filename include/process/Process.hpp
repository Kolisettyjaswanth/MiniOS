#ifndef MINIOS_PROCESS_PROCESS_HPP
#define MINIOS_PROCESS_PROCESS_HPP

#include <array>
#include <cstdint>
#include <string>

namespace minios::process {

using Pid = std::uint64_t;

enum class ProcessState {
    New,
    Ready,
    Running,
    Waiting,
    Terminated
};

// Educational PCB. The context fields are simulator data, not host CPU state.
struct ProcessContext {
    std::uint64_t programCounter = 0;
    std::array<std::uint64_t, 8> registers{};
};

struct Process {
    Pid pid = 0;
    std::string name;
    ProcessState state = ProcessState::New;
    std::uint64_t arrivalTime = 0;
    std::uint64_t burstTime = 0;
    std::uint64_t remainingBurstTime = 0;
    std::uint64_t priority = 0;
    ProcessContext context;
};

const char* stateName(ProcessState state) noexcept;

} // namespace minios::process

#endif // MINIOS_PROCESS_PROCESS_HPP
