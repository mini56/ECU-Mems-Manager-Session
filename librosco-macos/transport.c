/* Native macOS POSIX transport for the shared ROSCO protocol. */
#include "../rosco.h"
#include "../ecucommunicationtraceio.h"
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

void mems_init(mems_info *info)
{
    if (!info) return;
    info->sd = -1;
    info->read_timeout_ms = 100;
    info->mutex_initialized = false;
    pthread_mutexattr_t attr;
    if (pthread_mutexattr_init(&attr) != 0) return;
    if (pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE) == 0)
        info->mutex_initialized = pthread_mutex_init(&info->mutex, &attr) == 0;
    pthread_mutexattr_destroy(&attr);
}

bool mems_lock(mems_info *info)
{
    return info && info->mutex_initialized && pthread_mutex_lock(&info->mutex) == 0;
}

void mems_unlock(mems_info *info)
{
    if (info && info->mutex_initialized) pthread_mutex_unlock(&info->mutex);
}

bool mems_is_connected(mems_info *info)
{
    return info && info->mutex_initialized && info->sd >= 0;
}

void mems_disconnect(mems_info *info)
{
    if (!mems_lock(info)) return;
    if (info->sd >= 0) {
        close(info->sd);
        info->sd = -1;
    }
    mems_unlock(info);
}

void mems_cleanup(mems_info *info)
{
    if (!info || !info->mutex_initialized) return;
    mems_disconnect(info);
    pthread_mutex_destroy(&info->mutex);
    info->mutex_initialized = false;
}

librosco_version mems_get_lib_version(void)
{
    const librosco_version version = {0, 1, 12};
    return version;
}

static bool open_serial(mems_info *info, const char *path)
{
    if (!path || !*path) return false;
    int fd = open(path, O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return false;
    struct termios config;
    if (ioctl(fd, TIOCEXCL) < 0 || tcgetattr(fd, &config) < 0) {
        close(fd);
        return false;
    }
    cfmakeraw(&config);
    config.c_cflag &= ~(CSIZE | PARENB | CSTOPB | CRTS_IFLOW | CCTS_OFLOW | HUPCL);
    config.c_cflag |= CS8 | CLOCAL | CREAD;
    config.c_iflag &= ~(IXON | IXOFF | IXANY);
    config.c_cc[VMIN] = 0;
    config.c_cc[VTIME] = 0;
    if (cfsetispeed(&config, B9600) < 0 ||
        cfsetospeed(&config, B9600) < 0 ||
        tcsetattr(fd, TCSANOW, &config) < 0 ||
        tcflush(fd, TCIOFLUSH) < 0) {
        close(fd);
        return false;
    }
    /* Some USB serial drivers expose no modem control lines. */
    int lines = TIOCM_DTR | TIOCM_RTS;
    if (ioctl(fd, TIOCMBIC, &lines) < 0 &&
        errno != ENOTTY && errno != EINVAL && errno != ENOTSUP) {
        close(fd);
        return false;
    }
    info->read_timeout_ms = 100;
    info->sd = fd;
    return true;
}

bool mems_connect(mems_info *info, const char *path)
{
    if (!mems_lock(info)) return false;
    const bool ok = mems_is_connected(info) || open_serial(info, path);
    mems_unlock(info);
    return ok;
}

static int64_t monotonic_ms(void)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return -1;
    return (int64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

/* Return only when the requested event is available or its fixed deadline
 * expires. Signals and partial reads cannot restart the full timeout. */
static bool wait_for(int fd, short events, int64_t deadline)
{
    for (;;) {
        const int64_t now = monotonic_ms();
        if (now < 0 || now >= deadline) return false;
        struct pollfd p = {fd, events, 0};
        const int rc = poll(&p, 1, (int)(deadline - now));
        if (rc < 0 && errno == EINTR) continue;
        if (rc <= 0 || (p.revents & (POLLERR | POLLHUP | POLLNVAL))) return false;
        return (p.revents & events) != 0;
    }
}

int16_t mems_read_serial(mems_info *info, uint8_t *buffer, uint16_t quantity)
{
    if (!mems_is_connected(info) || !buffer || quantity == 0 || quantity > INT16_MAX)
        return 0;
    const int64_t start = monotonic_ms();
    if (start < 0) return 0;
    const int64_t hard_deadline = start + info->read_timeout_ms + 2 * quantity;
    int64_t deadline = start + info->read_timeout_ms;
    uint16_t total = 0;
    while (total < quantity && wait_for(info->sd, POLLIN, deadline)) {
        const ssize_t n = read(info->sd, buffer + total, quantity - total);
        if (n < 0 && (errno == EINTR || errno == EAGAIN)) continue;
        if (n <= 0) break;
        ecu_trace_bytes("RX", buffer + total, (size_t)n);
        total += (uint16_t)n;
        const int64_t now = monotonic_ms();
        if (now < 0) break;
        deadline = now + info->read_timeout_ms;
        if (deadline > hard_deadline) deadline = hard_deadline;
    }
    return (int16_t)total;
}

int16_t mems_write_serial(mems_info *info, uint8_t *buffer, uint16_t quantity)
{
    if (!mems_is_connected(info) || !buffer || quantity == 0 || quantity > INT16_MAX)
        return -1;
    const int64_t start = monotonic_ms();
    if (start < 0) return -1;
    const int64_t deadline = start + 100 + 2 * quantity;
    uint16_t total = 0;
    while (total < quantity && wait_for(info->sd, POLLOUT, deadline)) {
        const ssize_t n = write(info->sd, buffer + total, quantity - total);
        if (n < 0 && (errno == EINTR || errno == EAGAIN)) continue;
        if (n <= 0) break;
        ecu_trace_bytes("TX", buffer + total, (size_t)n);
        total += (uint16_t)n;
    }
    return total == quantity ? (int16_t)total : -1;
}
