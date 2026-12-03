// Environment mock for the config target: every attempt to start a child process fails.
// A fuzzed config can name a `command` module or a `command`/`command-raw` logo, which upstream
// runs through /bin/sh; under the fuzzer that would execute arbitrary input. fastfetch already
// handles a failed spawn (it reports the error and carries on), so only process creation changes.
#include <errno.h>
#include <spawn.h>
#include <sys/types.h>
#include <unistd.h>

int posix_spawnp(pid_t* pid, const char* file, const posix_spawn_file_actions_t* fa,
                 const posix_spawnattr_t* attr, char* const argv[], char* const envp[]) {
    (void) pid; (void) file; (void) fa; (void) attr; (void) argv; (void) envp;
    return ENOSYS;
}

int posix_spawn(pid_t* pid, const char* file, const posix_spawn_file_actions_t* fa,
                const posix_spawnattr_t* attr, char* const argv[], char* const envp[]) {
    (void) pid; (void) file; (void) fa; (void) attr; (void) argv; (void) envp;
    return ENOSYS;
}

pid_t fork(void) {
    errno = ENOSYS;
    return -1;
}

pid_t vfork(void) {
    errno = ENOSYS;
    return -1;
}
