#pragma once
#include <sys/types.h>

#include <string>
#include <vector>

namespace wd {

class Pty {
public:
    ~Pty();
    bool start(const std::vector<std::string>& argv, const std::vector<std::string>& env, const std::string& cwd, int cols, int rows);
    int read(std::string& out, size_t max);
    void write(const std::string& data);
    void resize(int cols, int rows);
    bool running();
    int exitCode() const { return exitCode_; }
    void hangup();
    const std::string& error() const { return error_; }

private:
    int fd_ = -1;
    pid_t pid_ = -1;
    int exitCode_ = -1;
    std::string pending_;
    std::string error_;
    void flush();
};

}
