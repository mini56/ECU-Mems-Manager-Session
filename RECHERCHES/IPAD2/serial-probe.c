/* ECU MEMS / iPad 2 Linux: standalone USB serial bench test.
 * Linux UAPI termios2, exact requested speeds, no external libraries.
 * Never connect an ECU during this test. Opening can change modem signals.
 * No arbitrary messages or ECU protocol commands are implemented here.
 */
#define _POSIX_C_SOURCE 200809L
#include <asm/termbits.h>
#include <asm/ioctls.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SIZE 256
#define ROUNDS 3
#define TIMEOUT_MS 2000

static int64_t monotonic_ms(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) < 0) return -1;
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* Return 1 when ready, 0 on timeout, -1 on error/disconnect. */
static int ready(int fd, short events, int64_t deadline) {
    for (;;) {
        int64_t now = monotonic_ms();
        if (now < 0) return -1;
        if (now >= deadline) { errno = ETIMEDOUT; return 0; }
        struct pollfd f = { .fd = fd, .events = events };
        int n = poll(&f, 1, (int)(deadline - now));
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) return -1;
        if (n == 0) { errno = ETIMEDOUT; return 0; }
        if (f.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            errno = EIO; return -1;
        }
        if (f.revents & events) return 1;
    }
}

/* One shared deadline bounds each phase; no unbounded wait or busy spin. */
static int transfer(int fd, unsigned char *buf, size_t len, int sending,
                    size_t *done, unsigned baud) {
    int64_t now = monotonic_ms();
    if (now < 0) return -1;
    int64_t deadline = now + TIMEOUT_MS + (int64_t)len * 10000 / baud;
    *done = 0;
    while (*done < len) {
        if (ready(fd, sending ? POLLOUT : POLLIN, deadline) != 1) return -1;
        ssize_t n = sending ? write(fd, buf + *done, len - *done)
                            : read(fd, buf + *done, len - *done);
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) continue;
        if (n < 0) return -1;
        if (n == 0) { errno = EIO; return -1; }
        *done += (size_t)n;
    }
    return 0;
}

static int configure(int fd, const struct termios2 *old, unsigned baud) {
    struct termios2 t = *old, actual;
    t.c_iflag = 0;
    t.c_oflag = 0;
    t.c_lflag = 0;
    t.c_cflag = BOTHER | CLOCAL | CREAD | CS8;
    memset(t.c_cc, 0, sizeof t.c_cc);
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 0;
    t.c_ispeed = baud;
    t.c_ospeed = baud;
    if (ioctl(fd, TCSETS2, &t) < 0 || ioctl(fd, TCGETS2, &actual) < 0)
        return -1;
    if (actual.c_ispeed != baud || actual.c_ospeed != baud ||
        (actual.c_cflag & (CSIZE | PARENB | CSTOPB | CRTSCTS)) != CS8 ||
        !(actual.c_cflag & CREAD)) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

static void usage(const char *p) {
    fprintf(stderr,
        "Usage: %s /dev/ttyUSBn <baud> [--loopback]\n"
        "ECU DEBRANCHE. Sans --loopback: configuration seule, aucun octet emis.\n"
        "Avec --loopback: uniquement montage de test TX/RX compatible.\n", p);
}

int main(int argc, char **argv) {
    if (argc != 3 && argc != 4) { usage(argv[0]); return 64; }
    int loop = argc == 4 && strcmp(argv[3], "--loopback") == 0;
    if (argc == 4 && !loop) { usage(argv[0]); return 64; }
    char *end = NULL;
    errno = 0;
    unsigned long baud = strtoul(argv[2], &end, 10);
    if (errno || !*argv[2] || *end || baud < 300 || baud > 1000000) {
        usage(argv[0]); return 64;
    }

    int fd = open(argv[1], O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) { perror("open"); return 2; }
    int result = 2, saved = 0, exclusive = 0;
    struct termios2 old;
    struct stat st;
    if (fstat(fd, &st) < 0 || !S_ISCHR(st.st_mode)) {
        fprintf(stderr, "Port non caractere ou inaccessible\n"); goto out;
    }
    if (ioctl(fd, TIOCEXCL) < 0) { perror("TIOCEXCL"); goto out; }
    exclusive = 1;
    if (ioctl(fd, TCGETS2, &old) < 0) { perror("TCGETS2"); goto out; }
    saved = 1;
    if (configure(fd, &old, (unsigned)baud) < 0) {
        perror("Configuration serie"); goto out;
    }
    printf("CONFIGURATION_SERIE_OK port=%s baud=%lu 8N1\n", argv[1], baud);
    printf("Vitesse relue par le pilote, pas mesuree physiquement.\n");
    if (!loop) {
        printf("TX_RX_NON_TESTE (aucun octet envoye)\n");
        result = 0;
        goto out;
    }
    for (unsigned round = 0; round < ROUNDS; ++round) {
        unsigned char tx[SIZE], rx[SIZE];
        size_t sent = 0, received = 0;
        /* Distinct deterministic pattern includes every byte value. */
        for (unsigned i = 0; i < SIZE; ++i)
            tx[i] = (unsigned char)(i * 73U + round * 29U);
        if (ioctl(fd, TCFLSH, TCIOFLUSH) < 0) {
            perror("Purge serie"); goto out;
        }
        if (transfer(fd, tx, SIZE, 1, &sent, (unsigned)baud) < 0) {
            fprintf(stderr, "Tour %u: TX %zu/%d: %s\n",
                    round + 1, sent, SIZE, strerror(errno)); goto out;
        }
        if (transfer(fd, rx, SIZE, 0, &received, (unsigned)baud) < 0) {
            fprintf(stderr, "Tour %u: RX %zu/%d: %s\n",
                    round + 1, received, SIZE, strerror(errno)); goto out;
        }
        if (memcmp(tx, rx, SIZE) != 0) {
            size_t i = 0;
            while (i < SIZE && tx[i] == rx[i]) ++i;
            fprintf(stderr, "Tour %u: divergence octet %zu\n", round + 1, i);
            goto out;
        }
        printf("Tour %u: %zu octets emis, %zu recus identiques\n",
               round + 1, sent, received);
    }
    printf("BOUCLE_SERIE_OK: %d octets controles; ne prouve pas une reponse ECU.\n",
           SIZE * ROUNDS);
    result = 0;
out:
    if (saved && ioctl(fd, TCSETS2, &old) < 0) {
        perror("Restauration configuration"); result = 2;
    }
    if (exclusive && ioctl(fd, TIOCNXCL) < 0) {
        perror("Liberation port"); result = 2;
    }
    if (close(fd) < 0) { perror("close"); result = 2; }
    return result;
}
