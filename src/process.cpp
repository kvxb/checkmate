#include "util/process.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unistd.h>

ProcessResult run_process(const std::string& command) {
    char temp_name[] = "/tmp/checkmate_err_XXXXXX";
    int fd = mkstemp(temp_name);
    if (fd != -1) close(fd);
    
    std::string full_cmd = command + " 2>" + temp_name;
    
    std::array<char, 256> buffer;
    std::string stdout_output;
    int exit_code = -1;

    FILE* pipe = popen(full_cmd.c_str(), "r");
    if (!pipe) {
        throw std::runtime_error("popen() failed!");
    }
    
    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        stdout_output += buffer.data();
    }
    
    exit_code = pclose(pipe);
    if (WIFEXITED(exit_code)) {
        exit_code = WEXITSTATUS(exit_code);
    }
    
    std::string stderr_output;
    std::ifstream err_stream(temp_name);
    if (err_stream) {
        std::stringstream ss;
        ss << err_stream.rdbuf();
        stderr_output = ss.str();
    }
    std::filesystem::remove(temp_name);

    return {exit_code, stdout_output, stderr_output};
}

ProcessResult run_process(const std::vector<std::string>& args) {
    if (args.empty()) return {-1, "", ""};
    
    std::string command;
    for (size_t i = 0; i < args.size(); ++i) {
        if (i > 0) command += " ";
        command += "'";
        for (char c : args[i]) {
            if (c == '\'') command += "'\"'\"'";
            else command += c;
        }
        command += "'";
    }
    return run_process(command);
}
