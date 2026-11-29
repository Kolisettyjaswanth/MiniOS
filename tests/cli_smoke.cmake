if(NOT DEFINED MINIOS_EXECUTABLE OR NOT DEFINED TEST_DATA_DIR)
    message(FATAL_ERROR "MINIOS_EXECUTABLE and TEST_DATA_DIR must be provided")
endif()

execute_process(
    COMMAND "${MINIOS_EXECUTABLE}"
    INPUT_FILE "${TEST_DATA_DIR}/cli_session.txt"
    OUTPUT_VARIABLE session_output
    ERROR_VARIABLE session_error
    RESULT_VARIABLE session_status
)
if(NOT session_status EQUAL 0)
    message(FATAL_ERROR "CLI session returned ${session_status}: ${session_error}")
endif()

foreach(expected
        "MiniOS [Version 0.1.0]"
        "Available commands:"
        "MiniOS Version 0.1.0"
        "Process Management (deterministic single-CPU simulation)"
        "Created PID 1 (P1) in Ready state."
        "Program counter: 0"
        "simulated context restored"
        "context saved; state is Waiting"
        "Process simulation reset; process table and queues are empty, next PID is 1."
        "This module will be implemented in Phase 3."
        "This module will be implemented in Phase 4."
        "This module will be implemented in Phase 5."
        "This module will be implemented in Phase 6."
        "This module will be implemented in Phase 7."
        "This module will be implemented in Phase 8."
        "This module will be implemented in Phase 9."
        "This module will be implemented in Phase 10."
        "clear screen is available"
        "Exiting MiniOS.")
    string(FIND "${session_output}" "${expected}" found)
    if(found EQUAL -1)
        message(FATAL_ERROR "CLI output is missing expected text: ${expected}")
    endif()
endforeach()

string(ASCII 27 ansi_escape)
string(FIND "${session_output}" "${ansi_escape}" escape_found)
if(NOT escape_found EQUAL -1)
    message(FATAL_ERROR "Redirected CLI output unexpectedly contains ANSI escape codes")
endif()
string(FIND "${session_error}" "'unknown' is not recognized" unknown_found)
if(unknown_found EQUAL -1)
    message(FATAL_ERROR "CLI did not report the unknown command")
endif()

execute_process(
    COMMAND "${MINIOS_EXECUTABLE}"
    INPUT_FILE "${TEST_DATA_DIR}/empty_session.txt"
    OUTPUT_VARIABLE eof_output
    ERROR_VARIABLE eof_error
    RESULT_VARIABLE eof_status
)
if(NOT eof_status EQUAL 0 OR NOT eof_error STREQUAL "")
    message(FATAL_ERROR "EOF session failed: status=${eof_status}, stderr=${eof_error}")
endif()
string(FIND "${eof_output}" "MiniOS:\\>" prompt_found)
if(prompt_found EQUAL -1)
    message(FATAL_ERROR "EOF session did not display its prompt")
endif()
