/*
 * reclaim — run a command under this binary's own TCC identity.
 *
 * Why this exists: when Claude Desktop runs a shell command, it does so through
 * a helper that "disclaims" responsibility, so macOS attributes file access to a
 * versioned engine binary that changes on every update and has no Full Disk
 * Access. This wrapper re-takes responsibility for ITSELF: you grant THIS binary
 * Full Disk Access once, and commands run through it inherit that access.
 *
 * Mechanism: posix_spawn with the private responsibility_spawnattrs_setdisclaim
 * attribute makes the re-spawned copy its own responsible process, so TCC checks
 * THIS binary's signature. stdin/stdout/stderr are inherited throughout, so
 * output and exit codes flow straight back to the caller.
 *
 * Usage:  reclaim '<shell command>'
 */
#include <spawn.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <mach-o/dyld.h>

/* Private libSystem symbol, stable since macOS 10.14. */
extern int responsibility_spawnattrs_setdisclaim(posix_spawnattr_t *attrs, int disclaim);
extern char **environ;

static int wait_for(pid_t pid) {
    int status;
    if (waitpid(pid, &status, 0) < 0) {
        perror("reclaim: waitpid");
        return 1;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return 1;
}

/* Stage 1: re-spawn this exact binary with disclaim set. */
static int run_stage1(const char *cmd) {
    char self[4096];
    uint32_t n = sizeof(self);
    if (_NSGetExecutablePath(self, &n) != 0) {
        fprintf(stderr, "reclaim: cannot locate self\n");
        return 1;
    }
    char resolved[4096];
    char *me = realpath(self, resolved);
    if (!me) {
        me = self;
    }

    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    if (responsibility_spawnattrs_setdisclaim(&attr, 1) != 0) {
        fprintf(stderr, "reclaim: setdisclaim unavailable on this OS\n");
        posix_spawnattr_destroy(&attr);
        return 1;
    }
    setenv("__IKRIV_RECLAIM_STAGE_2", "1", 1);
    char *argv[] = {me, (char *)cmd, NULL};
    pid_t pid;
    int rc = posix_spawn(&pid, me, NULL, &attr, argv, environ);
    posix_spawnattr_destroy(&attr);
    if (rc != 0) {
        fprintf(stderr, "reclaim: re-spawn failed: %s\n", strerror(rc));
        return 1;
    }
    return wait_for(pid);
}

/* Stage 2: we are the disclaimed copy. Our own signature is what TCC checks and
 * it has Full Disk Access. Spawn the shell as a CHILD (never exec, or TCC would
 * re-evaluate against zsh's image); the child inherits us as responsible. */
static int run_stage2(const char *cmd) {
    char *argv[] = {"/bin/zsh", "-c", (char *)cmd, NULL};
    pid_t pid;
    int rc = posix_spawn(&pid, "/bin/zsh", NULL, NULL, argv, environ);
    if (rc != 0) {
        fprintf(stderr, "reclaim: cannot start /bin/zsh: %s\n", strerror(rc));
        return 126;
    }
    return wait_for(pid);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "usage: reclaim '<shell command>'\n");
        return 2;
    }
    if (getenv("__IKRIV_RECLAIM_STAGE_2")) {
        unsetenv("__IKRIV_RECLAIM_STAGE_2");
        return run_stage2(argv[1]);
    }
    return run_stage1(argv[1]);
}
