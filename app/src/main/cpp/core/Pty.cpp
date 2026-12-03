#include "Pty.h"

#include <errno.h>
#include <fcntl.h>
#include <pty.h>
#include <signal.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>

namespace wd {

Pty::~Pty() { hangup(); }

bool Pty::start(const std::vector<std::string>& argv, const std::vector<std::string>& env, const std::string& cwd, int cols, int rows) {
    if (argv.empty()) {
        error_ = "Nothing to run";
        return false;
    }
    std::vector<char*> av, ev;
    for (auto& a : argv) av.push_back(const_cast<char*>(a.c_str()));
    av.push_back(nullptr);
    for (auto& e : env) ev.push_back(const_cast<char*>(e.c_str()));
    ev.push_back(nullptr);
    struct winsize ws;
    memset(&ws, 0, sizeof ws);
    ws.ws_col = (unsigned short)std::max(2, cols);
    ws.ws_row = (unsigned short)std::max(2, rows);
    long maxFd = sysconf(_SC_OPEN_MAX);
    if (maxFd <= 0 || maxFd > 65536) maxFd = 4096;
    int master = -1;
    pid_t pid = forkpty(&master, nullptr, nullptr, &ws);
    if (pid < 0) {
        error_ = strerror(errno);
        return false;
    }
    if (pid == 0) {
        sigset_t none;
        sigemptyset(&none);
        sigprocmask(SIG_SETMASK, &none, nullptr);
        for (int s = 1; s < 32; s++) signal(s, SIG_DFL);
        for (long f = 3; f < maxFd; f++) close((int)f);
        if (!cwd.empty()) {
            if (chdir(cwd.c_str()) != 0) {
                const char* msg = "Couldn't open the working folder\r\n";
                ::write(1, msg, strlen(msg));
            }
        }
        execve(av[0], av.data(), ev.data());
        const char* msg = "Couldn't start the Linux environment\r\n";
        ::write(1, msg, strlen(msg));
        _exit(127);
    }
    fd_ = master;
    pid_ = pid;
    int fl = fcntl(fd_, F_GETFL);
    fcntl(fd_, F_SETFL, fl | O_NONBLOCK);
    fcntl(fd_, F_SETFD, FD_CLOEXEC);
    return true;
}

int Pty::read(std::string& out, size_t max) {
    if (fd_ < 0) return -1;
    flush();
    char buf[16384];
    size_t total = 0;
    while (total < max) {
        ssize_t n = ::read(fd_, buf, sizeof buf);
        if (n > 0) {
            out.append(buf, (size_t)n);
            total += (size_t)n;
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) break;
        running();
        close(fd_);
        fd_ = -1;
        return total > 0 ? (int)total : -1;
    }
    return (int)total;
}

void Pty::write(const std::string& data) {
    if (fd_ < 0 || data.empty()) return;
    pending_ += data;
    flush();
}

void Pty::flush() {
    while (fd_ >= 0 && !pending_.empty()) {
        ssize_t n = ::write(fd_, pending_.data(), pending_.size());
        if (n > 0) {
            pending_.erase(0, (size_t)n);
            continue;
        }
        if (n < 0 && errno == EINTR) continue;
        break;
    }
}

void Pty::resize(int cols, int rows) {
    if (fd_ < 0) return;
    struct winsize ws;
    memset(&ws, 0, sizeof ws);
    ws.ws_col = (unsigned short)std::max(2, cols);
    ws.ws_row = (unsigned short)std::max(2, rows);
    ioctl(fd_, TIOCSWINSZ, &ws);
}

bool Pty::running() {
    if (pid_ <= 0) return false;
    int status = 0;
    pid_t r = waitpid(pid_, &status, WNOHANG);
    if (r == 0) return true;
    if (r == pid_) exitCode_ = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + (WIFSIGNALED(status) ? WTERMSIG(status) : 0);
    pid_ = -1;
    return false;
}

void Pty::hangup() {
    if (pid_ > 0) {
        kill(pid_, SIGHUP);
        kill(pid_, SIGTERM);
        int status = 0;
        if (waitpid(pid_, &status, WNOHANG) == 0) {
            usleep(20000);
            if (waitpid(pid_, &status, WNOHANG) == 0) {
                kill(pid_, SIGKILL);
                waitpid(pid_, &status, 0);
            }
        }
        pid_ = -1;
    }
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
}

}
