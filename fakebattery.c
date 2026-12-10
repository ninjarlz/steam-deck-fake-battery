#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef POWER_SUPPLY_ROOT
#define POWER_SUPPLY_ROOT "/sys/class/power_supply"
#endif

typedef FILE *(*open_stream)(const char *, const char *);

static open_stream real_fopen;
static open_stream real_fopen64;
static pthread_once_t resolve_once = PTHREAD_ONCE_INIT;
static atomic_flag logged = ATOMIC_FLAG_INIT;

static void resolve_symbols(void)
{
    real_fopen = (open_stream)dlsym(RTLD_NEXT, "fopen");
    real_fopen64 = (open_stream)dlsym(RTLD_NEXT, "fopen64");
}

static char *replacement(const char *path, const char *mode, open_stream open_file)
{
    static const char prefix[] = POWER_SUPPLY_ROOT "/";
    static char offline[] = "0\n";
    static char discharging[] = "Discharging\n";
    const char *enabled = getenv("FAKE_BATTERY");

    if (!enabled || strcmp(enabled, "1") != 0)
        return NULL;
    if (strcmp(mode, "r") != 0 && strcmp(mode, "rb") != 0 &&
        strcmp(mode, "re") != 0 && strcmp(mode, "rbe") != 0 &&
        strcmp(mode, "reb") != 0)
        return NULL;
    if (strncmp(path, prefix, sizeof(prefix) - 1) != 0)
        return NULL;

    const char *device = path + sizeof(prefix) - 1;
    const char *attribute = strchr(device, '/');
    if (!attribute)
        return NULL;
    size_t length = (size_t)(attribute - device);
    if (!length || length > NAME_MAX ||
        (length == 1 && device[0] == '.') ||
        (length == 2 && memcmp(device, "..", 2) == 0))
        return NULL;

    int online = strcmp(attribute + 1, "online") == 0;
    if (!online && strcmp(attribute + 1, "status") != 0)
        return NULL;

    char type_path[sizeof(prefix) + NAME_MAX + sizeof("/type")];
    snprintf(type_path, sizeof(type_path), "%s%.*s/type", prefix, (int)length, device);
    FILE *type_file = open_file(type_path, "re");
    if (!type_file)
        return NULL;

    char type[64];
    int read_type = fgets(type, sizeof(type), type_file) != NULL;
    fclose(type_file);
    if (!read_type)
        return NULL;

    if (!online)
        return strcmp(type, "Battery\n") == 0 ? discharging : NULL;

    // Steam Deck AC adapters are exposed as Mains on the target sysfs layout.
    return strcmp(type, "Mains\n") == 0 ? offline : NULL;
}

static FILE *open_with_override(const char *path, const char *mode, int large_file)
{
    int entry_errno = errno;
    pthread_once(&resolve_once, resolve_symbols);
    open_stream open_file = large_file && real_fopen64 ? real_fopen64 : real_fopen;
    if (!open_file) {
        errno = ENOSYS;
        return NULL;
    }

    errno = entry_errno;
    FILE *file = open_file(path, mode);
    if (!file)
        return NULL;

    int open_errno = errno;
    char *value = replacement(path, mode, open_file);
    if (value) {
        FILE *fake = fmemopen(value, strlen(value), "r");
        if (fake) {
            fclose(file);
            file = fake;
            if (getenv("FAKE_BATTERY_DEBUG") &&
                !atomic_flag_test_and_set_explicit(&logged, memory_order_relaxed)) {
                static const char message[] = "[fakebattery] substituted power_supply read\n";
                ssize_t written = write(STDERR_FILENO, message, sizeof(message) - 1);
                (void)written; // Debug output is best effort.
            }
        }
    }

    errno = open_errno;
    return file;
}

FILE *fopen(const char *path, const char *mode)
{
    return open_with_override(path, mode, 0);
}

FILE *fopen64(const char *path, const char *mode)
{
    return open_with_override(path, mode, 1);
}
