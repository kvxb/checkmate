#pragma once

#include <string>
#include <vector>

struct ProcessResult {
    int exit_code;
    std::string stdout_output;
    std::string stderr_output;
};

ProcessResult run_process(const std::string& command);
ProcessResult run_process(const std::vector<std::string>& args);
