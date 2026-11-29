#include "process/ProcessManager.hpp"

#include <algorithm>
#include <limits>

namespace minios::process {

const char* stateName(ProcessState state) noexcept
{
    switch (state) {
    case ProcessState::New: return "New";
    case ProcessState::Ready: return "Ready";
    case ProcessState::Running: return "Running";
    case ProcessState::Waiting: return "Waiting";
    case ProcessState::Terminated: return "Terminated";
    }
    return "Unknown";
}

bool ProcessManager::create(const std::string& name, std::uint64_t arrivalTime,
                            std::uint64_t burstTime, std::uint64_t priority,
                            Pid& createdPid, std::string& error)
{
    if (name.empty()) {
        error = "process name must not be empty";
        return false;
    }
    if (burstTime == 0) {
        error = "CPU burst time must be greater than zero";
        return false;
    }
    if (!pidAvailable_) {
        error = "PID space is exhausted; reset the simulation to start a new session";
        return false;
    }

    Process process;
    process.pid = nextPid_;
    process.name = name;
    process.arrivalTime = arrivalTime;
    process.burstTime = burstTime;
    process.remainingBurstTime = burstTime;
    process.priority = priority;
    process.state = ProcessState::Ready;
    processes_.emplace(process.pid, process);
    readyQueue_.push_back(process.pid);
    createdPid = process.pid;
    if (nextPid_ == std::numeric_limits<Pid>::max()) {
        pidAvailable_ = false;
    } else {
        ++nextPid_;
    }
    error.clear();
    return true;
}

bool ProcessManager::dispatch(Pid pid, std::string& error)
{
    const auto found = processes_.find(pid);
    if (found == processes_.end()) {
        error = "unknown PID " + std::to_string(pid);
        return false;
    }
    if (runningPid_ != 0) {
        error = "CPU is already running PID " + std::to_string(runningPid_);
        return false;
    }
    if (found->second.state != ProcessState::Ready) {
        error = "PID " + std::to_string(pid) + " is not Ready";
        return false;
    }
    const auto queued = std::find(readyQueue_.begin(), readyQueue_.end(), pid);
    if (queued == readyQueue_.end()) {
        error = "ready queue invariant is broken for PID " + std::to_string(pid);
        return false;
    }

    readyQueue_.erase(queued);
    found->second.state = ProcessState::Running;
    runningPid_ = pid;
    error.clear();
    return true;
}

bool ProcessManager::dispatchNext(std::string& error)
{
    if (readyQueue_.empty()) {
        error = "ready queue is empty";
        return false;
    }
    return dispatch(readyQueue_.front(), error);
}

bool ProcessManager::enqueue(std::deque<Pid>& queue, Pid pid, std::string& error)
{
    if (std::find(queue.begin(), queue.end(), pid) != queue.end()) {
        error = "PID " + std::to_string(pid) + " is already in the target queue";
        return false;
    }
    queue.push_back(pid);
    return true;
}

bool ProcessManager::preempt(std::string& error)
{
    if (runningPid_ == 0) {
        error = "no process is running";
        return false;
    }
    Process& process = processes_.at(runningPid_);
    if (!enqueue(readyQueue_, runningPid_, error)) {
        return false;
    }
    process.state = ProcessState::Ready;
    runningPid_ = 0;
    error.clear();
    return true;
}

bool ProcessManager::block(std::string& error)
{
    if (runningPid_ == 0) {
        error = "no process is running";
        return false;
    }
    Process& process = processes_.at(runningPid_);
    if (!enqueue(waitingQueue_, runningPid_, error)) {
        return false;
    }
    process.state = ProcessState::Waiting;
    runningPid_ = 0;
    error.clear();
    return true;
}

bool ProcessManager::wake(Pid pid, std::string& error)
{
    const auto found = processes_.find(pid);
    if (found == processes_.end()) {
        error = "unknown PID " + std::to_string(pid);
        return false;
    }
    if (found->second.state != ProcessState::Waiting) {
        error = "PID " + std::to_string(pid) + " is not Waiting";
        return false;
    }
    const auto queued = std::find(waitingQueue_.begin(), waitingQueue_.end(), pid);
    if (queued == waitingQueue_.end()) {
        error = "waiting queue invariant is broken for PID " + std::to_string(pid);
        return false;
    }
    if (std::find(readyQueue_.begin(), readyQueue_.end(), pid) != readyQueue_.end()) {
        error = "PID " + std::to_string(pid) + " is already in the ready queue";
        return false;
    }

    waitingQueue_.erase(queued);
    readyQueue_.push_back(pid);
    found->second.state = ProcessState::Ready;
    error.clear();
    return true;
}

bool ProcessManager::terminate(Pid pid, std::string& error)
{
    const auto found = processes_.find(pid);
    if (found == processes_.end()) {
        error = "unknown PID " + std::to_string(pid);
        return false;
    }
    if (found->second.state == ProcessState::Terminated) {
        error = "PID " + std::to_string(pid) + " is already Terminated";
        return false;
    }
    if (found->second.state == ProcessState::Running && runningPid_ != pid) {
        error = "running process invariant is broken for PID " + std::to_string(pid);
        return false;
    }
    const auto ready = std::find(readyQueue_.begin(), readyQueue_.end(), pid);
    const auto waiting = std::find(waitingQueue_.begin(), waitingQueue_.end(), pid);
    if (found->second.state == ProcessState::Ready && ready == readyQueue_.end()) {
        error = "ready queue invariant is broken for PID " + std::to_string(pid);
        return false;
    }
    if (found->second.state == ProcessState::Waiting && waiting == waitingQueue_.end()) {
        error = "waiting queue invariant is broken for PID " + std::to_string(pid);
        return false;
    }

    if (ready != readyQueue_.end()) readyQueue_.erase(ready);
    if (waiting != waitingQueue_.end()) waitingQueue_.erase(waiting);
    if (runningPid_ == pid) runningPid_ = 0;
    found->second.state = ProcessState::Terminated;
    error.clear();
    return true;
}

void ProcessManager::reset() noexcept
{
    processes_.clear();
    readyQueue_.clear();
    waitingQueue_.clear();
    nextPid_ = 1;
    pidAvailable_ = true;
    runningPid_ = 0;
}

const std::map<Pid, Process>& ProcessManager::processes() const noexcept
{
    return processes_;
}

const Process* ProcessManager::find(Pid pid) const noexcept
{
    const auto found = processes_.find(pid);
    return found == processes_.end() ? nullptr : &found->second;
}

const Process* ProcessManager::running() const noexcept
{
    return runningPid_ == 0 ? nullptr : find(runningPid_);
}

const std::deque<Pid>& ProcessManager::readyQueue() const noexcept
{
    return readyQueue_;
}

const std::deque<Pid>& ProcessManager::waitingQueue() const noexcept
{
    return waitingQueue_;
}

bool ProcessManager::invariantsHold() const noexcept
{
    if (runningPid_ != 0) {
        const Process* current = find(runningPid_);
        if (current == nullptr || current->state != ProcessState::Running) return false;
    }
    for (std::size_t i = 0; i < readyQueue_.size(); ++i) {
        const Process* process = find(readyQueue_[i]);
        if (process == nullptr || process->state != ProcessState::Ready ||
            std::find(readyQueue_.begin(), readyQueue_.begin() + static_cast<std::ptrdiff_t>(i),
                      readyQueue_[i]) != readyQueue_.begin() + static_cast<std::ptrdiff_t>(i)) {
            return false;
        }
    }
    for (std::size_t i = 0; i < waitingQueue_.size(); ++i) {
        const Process* process = find(waitingQueue_[i]);
        if (process == nullptr || process->state != ProcessState::Waiting ||
            std::find(waitingQueue_.begin(), waitingQueue_.begin() + static_cast<std::ptrdiff_t>(i),
                      waitingQueue_[i]) != waitingQueue_.begin() + static_cast<std::ptrdiff_t>(i)) {
            return false;
        }
    }
    for (const auto& entry : processes_) {
        const Process& process = entry.second;
        const bool inReady = std::find(readyQueue_.begin(), readyQueue_.end(), process.pid) != readyQueue_.end();
        const bool inWaiting = std::find(waitingQueue_.begin(), waitingQueue_.end(), process.pid) != waitingQueue_.end();
        if ((process.state == ProcessState::Ready) != inReady ||
            (process.state == ProcessState::Waiting) != inWaiting ||
            (process.state == ProcessState::Running) != (runningPid_ == process.pid) ||
            (process.state == ProcessState::Terminated && (inReady || inWaiting))) {
            return false;
        }
    }
    return true;
}

} // namespace minios::process
