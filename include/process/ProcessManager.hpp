#ifndef MINIOS_PROCESS_PROCESS_MANAGER_HPP
#define MINIOS_PROCESS_PROCESS_MANAGER_HPP

#include "process/Process.hpp"

#include <deque>
#include <map>
#include <string>

namespace minios::process {

class ProcessManager {
public:
    bool create(const std::string& name, std::uint64_t arrivalTime,
                std::uint64_t burstTime, std::uint64_t priority,
                Pid& createdPid, std::string& error);
    bool dispatch(Pid pid, std::string& error);
    bool dispatchNext(std::string& error);
    bool preempt(std::string& error);
    bool block(std::string& error);
    bool wake(Pid pid, std::string& error);
    bool terminate(Pid pid, std::string& error);
    void reset() noexcept;

    const std::map<Pid, Process>& processes() const noexcept;
    const Process* find(Pid pid) const noexcept;
    const Process* running() const noexcept;
    const std::deque<Pid>& readyQueue() const noexcept;
    const std::deque<Pid>& waitingQueue() const noexcept;
    bool invariantsHold() const noexcept;

private:
    bool enqueue(std::deque<Pid>& queue, Pid pid, std::string& error);

    std::map<Pid, Process> processes_;
    std::deque<Pid> readyQueue_;
    std::deque<Pid> waitingQueue_;
    Pid nextPid_ = 1;
    bool pidAvailable_ = true;
    Pid runningPid_ = 0;
};

} // namespace minios::process

#endif // MINIOS_PROCESS_PROCESS_MANAGER_HPP
