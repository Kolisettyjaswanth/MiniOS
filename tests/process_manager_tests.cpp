#include "process/ProcessManager.hpp"

#include <cstdint>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void expect(bool condition, const std::string& description)
{
    if (!condition) {
        std::cerr << "FAIL: " << description << '\n';
        ++failures;
    }
}

bool create(minios::process::ProcessManager& manager, const std::string& name,
            std::uint64_t burst, minios::process::Pid& pid, std::string& error)
{
    return manager.create(name, 0, burst, 1, pid, error);
}

void testCreationAndValidation()
{
    minios::process::ProcessManager manager;
    std::string error;
    expect(manager.processes().empty() && manager.readyQueue().empty() &&
               manager.waitingQueue().empty() && manager.running() == nullptr,
           "new manager starts with an empty table and queues");
    expect(!manager.dispatchNext(error) && error == "ready queue is empty",
           "dispatch from an empty ready queue is rejected");
    expect(manager.invariantsHold(), "empty manager satisfies all invariants");
    minios::process::Pid first = 99;
    expect(create(manager, "P1", 10, first, error) && first == 1,
           "first process receives PID 1");
    minios::process::Pid second = 0;
    expect(create(manager, "P2", 5, second, error) && second == 2,
           "PIDs are unique and increase within a session");
    const auto* p = manager.find(first);
    expect(p != nullptr && p->state == minios::process::ProcessState::Ready &&
               p->burstTime == 10 && p->remainingBurstTime == 10 &&
               p->arrivalTime == 0 && p->priority == 1,
           "PCB fields and creation defaults are initialized");
    expect(p != nullptr && p->context.programCounter == 0 &&
               p->context.registers.size() == 8 && p->context.registers[7] == 0,
           "simulated context defaults to zeroed educational registers");
    const auto count = manager.processes().size();
    minios::process::Pid unused = 0;
    expect(!manager.create("", 0, 1, 0, unused, error), "empty name is rejected");
    expect(!manager.create("P0", 0, 0, 0, unused, error), "zero burst is rejected");
    expect(manager.processes().size() == count && manager.invariantsHold(),
           "invalid creation leaves the process table unchanged");
    expect(manager.find(999) == nullptr, "unknown PID lookup returns null");
}

void testTransitionsAndQueues()
{
    using minios::process::ProcessState;
    minios::process::ProcessManager manager;
    std::string error;
    minios::process::Pid one = 0, two = 0, three = 0;
    expect(create(manager, "P1", 10, one, error), "P1 creation succeeds");
    expect(create(manager, "P2", 5, two, error), "P2 creation succeeds");
    expect(create(manager, "P3", 4, three, error), "P3 creation succeeds");
    expect(manager.readyQueue().size() == 3 && manager.invariantsHold(),
           "every created Ready process is queued once");

    const auto readyBeforeInvalidWake = manager.readyQueue();
    const auto waitingBeforeInvalidWake = manager.waitingQueue();
    expect(!manager.wake(one, error), "Ready to Ready wake is rejected");
    expect(manager.find(one)->state == ProcessState::Ready &&
               manager.readyQueue() == readyBeforeInvalidWake &&
               manager.waitingQueue() == waitingBeforeInvalidWake && manager.invariantsHold(),
           "rejected wake leaves process state and queues unchanged");
    expect(!manager.preempt(error), "preempt without running process is rejected");
    expect(manager.running() == nullptr && manager.invariantsHold(),
           "rejected preemption leaves manager state unchanged");
    expect(manager.dispatch(two, error), "Ready to Running dispatch succeeds by PID");
    const auto readyCountBeforeRejectedDispatch = manager.readyQueue().size();
    expect(!manager.dispatch(one, error), "second Running process is rejected");
    expect(manager.running() != nullptr && manager.running()->pid == two &&
               manager.readyQueue().size() == readyCountBeforeRejectedDispatch && manager.invariantsHold(),
           "rejected second dispatch leaves the single-CPU state unchanged");
    expect(manager.preempt(error), "Running to Ready preemption succeeds");
    expect(manager.find(two)->state == ProcessState::Ready && manager.invariantsHold(),
           "preempted process is requeued Ready");
    expect(manager.dispatchNext(error) && manager.running()->pid == one,
           "dispatch without PID chooses the ready queue front");
    expect(manager.block(error), "Running to Waiting block succeeds");
    expect(manager.find(one)->state == ProcessState::Waiting && manager.invariantsHold(),
           "blocked process is in the waiting queue");
    const auto waitingBeforeInvalidDispatch = manager.waitingQueue();
    expect(!manager.dispatch(one, error), "Waiting to Running dispatch is rejected");
    expect(manager.find(one)->state == ProcessState::Waiting &&
               manager.waitingQueue() == waitingBeforeInvalidDispatch &&
               manager.running() == nullptr && manager.invariantsHold(),
           "rejected dispatch leaves Waiting process and queues unchanged");
    expect(manager.wake(one, error), "Waiting to Ready wake succeeds");
    expect(manager.find(one)->state == ProcessState::Ready && manager.invariantsHold(),
           "woken process returns to ready queue");

    expect(manager.terminate(three, error), "administrative Ready termination succeeds");
    expect(manager.find(three)->state == ProcessState::Terminated && manager.invariantsHold(),
           "terminated Ready process is removed from queues");
    expect(!manager.dispatch(three, error), "terminated process cannot resume");
    expect(!manager.terminate(three, error), "repeated termination is rejected");
    expect(!manager.wake(999, error), "unknown PID wake is rejected");

    expect(manager.dispatch(two, error), "Ready process can be dispatched after wake");
    expect(manager.block(error), "second process can block");
    expect(manager.waitingQueue().size() == 1, "waiting queue contains blocked process");
    expect(manager.terminate(two, error), "administrative Waiting termination succeeds");
    expect(manager.invariantsHold() && manager.waitingQueue().empty(),
           "terminated Waiting process is removed from waiting queue");
    expect(manager.dispatch(one, error), "Ready process can run after transitions");
    expect(manager.terminate(one, error), "running process termination succeeds");
    expect(manager.running() == nullptr && manager.invariantsHold(),
           "running termination clears CPU ownership");
    expect(!manager.terminate(999, error), "unknown PID termination is rejected");
}

void testDefaultContextStabilityAndReset()
{
    minios::process::ProcessManager manager;
    std::string error;
    minios::process::Pid pid = 0;
    expect(create(manager, "context", 3, pid, error), "context process creation succeeds");
    expect(manager.dispatch(pid, error), "context process dispatch succeeds");
    const auto context = manager.running()->context;
    expect(manager.preempt(error), "context process can be preempted");
    expect(manager.dispatch(pid, error), "context process can be restored");
    expect(manager.running()->context.programCounter == context.programCounter &&
               manager.running()->context.registers == context.registers,
           "zero-initialized simulated context remains unchanged across transitions");
    manager.reset();
    expect(manager.processes().empty() && manager.readyQueue().empty() &&
               manager.waitingQueue().empty() && manager.running() == nullptr &&
               manager.invariantsHold(), "reset clears all simulation state");
    minios::process::Pid restarted = 0;
    expect(create(manager, "new-session", 1, restarted, error) && restarted == 1,
           "reset starts a documented new PID session");
}

} // namespace

int main()
{
    testCreationAndValidation();
    testTransitionsAndQueues();
    testDefaultContextStabilityAndReset();
    if (failures != 0) {
        std::cerr << failures << " process manager test(s) failed.\n";
        return 1;
    }
    std::cout << "All process manager tests passed.\n";
    return 0;
}
