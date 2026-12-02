#include "policies.h"
#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char **argv) {
    std::string name = "fifo"; long capacity = 10; bool verbose = false, quiet = false;
    int opt; opterr = 0;
    while ((opt = getopt(argc, argv, "+p:n:vq")) != -1) {
        switch (opt) {
        case 'p': name = optarg; break;
        case 'n': { char *end; errno = 0; capacity = strtol(optarg, &end, 10);
            if (errno || *end || end == optarg || capacity <= 0 || capacity > INT_MAX) { std::cerr << "Invalid allocation\n"; return 2; } break; }
        case 'v': verbose = true; break;
        case 'q': quiet = true; break;
        default: std::cerr << "Usage: vmtrace [-p fifo|lru|clock|lfu] [-n pages] [-v|-q] command [args...]\n"; return 2;
        }
    }
    if (optind == argc || (quiet && verbose)) { std::cerr << "Missing command or conflicting output options\n"; return 2; }
    std::unique_ptr<Policy> policy;
    if (name == "fifo") policy.reset(new FIFO(capacity));
    else if (name == "lru") policy.reset(new LRU(capacity));
    else if (name == "clock") policy.reset(new Clock(capacity));
    else if (name == "lfu") policy.reset(new LFU(capacity));
    else { std::cerr << "Invalid policy\n"; return 2; }
    long size = sysconf(_SC_PAGESIZE); if (size <= 0) { std::cerr << "Cannot determine page size\n"; return 1; }
    pid_t child = fork();
    if (child < 0) { perror("fork"); return 1; }
    if (child == 0) {
        if (ptrace(PTRACE_TRACEME, 0, nullptr, nullptr) == -1) { perror("PTRACE_TRACEME"); _exit(126); }
        execvp(argv[optind], argv + optind); perror("execvp"); _exit(127);
    }
    int status = 0; pid_t result;
    do { result = waitpid(child, &status, 0); } while (result == -1 && errno == EINTR);
    if (result < 0) { perror("waitpid"); return 1; }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (!WIFSTOPPED(status)) { std::cerr << "Tracee did not stop\n"; return 1; }
    unsigned long long refs = 0, faults = 0; Page previous = 0; bool first = true;
    for (;;) {
        user_regs_struct regs{};
        if (ptrace(PTRACE_GETREGS, child, nullptr, &regs) == -1) { perror("PTRACE_GETREGS"); kill(child, SIGKILL); waitpid(child, nullptr, 0); return 1; }
        Page page = regs.rip / static_cast<unsigned long long>(size);
        ++refs; if (policy->access(page)) ++faults;
        bool changed = first || page != previous;
        if (!quiet && (verbose || changed)) {
            char line[160];
            int length = changed
                ? std::snprintf(line, sizeof line, "[%llu/%llu] At: %llx Page: %llx\n", refs, faults, static_cast<unsigned long long>(regs.rip), static_cast<unsigned long long>(page))
                : std::snprintf(line, sizeof line, "[%llu/%llu] At: %llx\n", refs, faults, static_cast<unsigned long long>(regs.rip));
            if (length > 0 && write(STDOUT_FILENO, line, static_cast<size_t>(length)) != length) {
                perror("write"); kill(child, SIGKILL); waitpid(child, nullptr, 0); return 1;
            }
        }
        previous = page; first = false;
        if (ptrace(PTRACE_SINGLESTEP, child, nullptr, nullptr) == -1) { perror("PTRACE_SINGLESTEP"); kill(child, SIGKILL); waitpid(child, nullptr, 0); return 1; }
        do { result = waitpid(child, &status, 0); } while (result == -1 && errno == EINTR);
        if (result < 0) { perror("waitpid"); return 1; }
        if (WIFEXITED(status) || WIFSIGNALED(status)) break;
        if (!WIFSTOPPED(status) || WSTOPSIG(status) != SIGTRAP) {
            std::cerr << "Tracee stopped by unexpected signal\n"; kill(child, SIGKILL); waitpid(child, nullptr, 0); return 1;
        }
    }
    std::printf("Page Allocation: %ld, RefCount: %llu, Page Faults: %llu (%.4f%%)\n", capacity, refs, faults, refs ? 100.0 * faults / refs : 0.0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}
