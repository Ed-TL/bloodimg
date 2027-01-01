// Starting other programs on Linux, and waking the window from another thread.
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/eventfd.h>
#include <sys/wait.h>
#include <unistd.h>

// The program belongs to nobody, so it goes on after this one and needs nobody to wait for its end.
int32_t native_start(const uint8_t *program, const uint8_t *argument) {
    int ends[2];
    if (pipe2(ends, O_CLOEXEC)) return errno;
    char *const args[] = {(char *)program, (char *)argument, NULL};
    pid_t child = fork();
    if (child == 0) {
        setsid();
        pid_t own = fork();
        if (own > 0) _exit(0);
        if (own == 0) execvp(args[0], args);
        // Only if it didn't start. Otherwise the pipe closes without a word.
        int error = errno;
        ssize_t n = write(ends[1], &error, sizeof error);
        (void)n;
        _exit(1);
    }
    int error = child < 0 ? errno : 0;
    close(ends[1]);
    if (child > 0) {
        while (waitpid(child, NULL, 0) < 0 && errno == EINTR) {}
        while (read(ends[0], &error, sizeof error) < 0 && errno == EINTR) {}
    }
    close(ends[0]);
    return error;
}

static int bell = -1;

int32_t native_bell_open(void) {
    if (bell < 0) bell = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    return bell;
}

void native_bell_ring(void) {
    uint64_t one = 1;
    ssize_t n = write(bell, &one, sizeof one);
    (void)n;
}

void native_bell_hush(void) {
    uint64_t rings;
    ssize_t n = read(bell, &rings, sizeof rings);
    (void)n;
}
