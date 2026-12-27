/* Fexox OS Project, EULA GPLv2
 * FsBench - простой бенчмарк FHFS vs FAT32
 * Вывод идёт в stdout (смотри в SysLogs)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>

#define BUF_SIZE     (64 * 1024)      /* 64 KB */
#define FILE_SIZE_MB 8               /* размер тестового файла в МБ */
#define SMALL_FILES  100              /* сколько мелких файлов создавать */

static double now_sec(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return 0.0;
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void print_result(const char *name, double sec, size_t bytes)
{
    double mb = (double)bytes / (1024.0 * 1024.0);
    double speed = (sec > 0.0001) ? mb / sec : 0.0;
    printf("%-28s %8.3f s   %8.1f MB/s\n", name, sec, speed);
}

/* ---------- Sequential Write ---------- */
static int seq_write(const char *path, size_t total_bytes)
{
    char *buf = malloc(BUF_SIZE);
    if (!buf) return -1;
    memset(buf, 0xA5, BUF_SIZE);

    int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (fd < 0) {
        free(buf);
        return -1;
    }

    double t0 = now_sec();
    size_t written = 0;
    while (written < total_bytes) {
        size_t chunk = (total_bytes - written > BUF_SIZE) ? BUF_SIZE : (total_bytes - written);
        ssize_t n = write(fd, buf, chunk);
        if (n <= 0) break;
        written += n;
    }
    fsync(fd);
    close(fd);
    double t1 = now_sec();

    print_result("Sequential Write", t1 - t0, written);
    free(buf);
    return (written == total_bytes) ? 0 : -1;
}

/* ---------- Sequential Read ---------- */
static int seq_read(const char *path, size_t total_bytes)
{
    char *buf = malloc(BUF_SIZE);
    if (!buf) return -1;

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        free(buf);
        return -1;
    }

    double t0 = now_sec();
    size_t read_bytes = 0;
    while (read_bytes < total_bytes) {
        size_t chunk = (total_bytes - read_bytes > BUF_SIZE) ? BUF_SIZE : (total_bytes - read_bytes);
        ssize_t n = read(fd, buf, chunk);
        if (n <= 0) break;
        read_bytes += n;
    }
    close(fd);
    double t1 = now_sec();

    print_result("Sequential Read ", t1 - t0, read_bytes);
    free(buf);
    return 0;
}

/* ---------- Random Write (много мелких) ---------- */
static int random_write(const char *path, size_t total_bytes)
{
    char *buf = malloc(4096);
    if (!buf) return -1;
    memset(buf, 0x5A, 4096);

    int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (fd < 0) {
        free(buf);
        return -1;
    }

    /* сначала создаём файл нужного размера */
    if (ftruncate(fd, total_bytes) != 0) {
        close(fd);
        free(buf);
        return -1;
    }

    double t0 = now_sec();
    size_t ops = total_bytes / 4096;
    for (size_t i = 0; i < ops; i++) {
        off_t off = (off_t)((i * 7919) % (total_bytes / 4096)) * 4096;  /* псевдо-random */
        if (lseek(fd, off, SEEK_SET) < 0) break;
        if (write(fd, buf, 4096) != 4096) break;
    }
    fsync(fd);
    close(fd);
    double t1 = now_sec();

    print_result("Random Write 4K", t1 - t0, total_bytes);
    free(buf);
    return 0;
}

/* ---------- Create many small files ---------- */
static int many_small_files(const char *dir)
{
    char path[256];
    char data[128];
    memset(data, 'X', sizeof(data));

    double t0 = now_sec();
    for (int i = 0; i < SMALL_FILES; i++) {
        snprintf(path, sizeof(path), "%s/f%04d.txt", dir, i);
        int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0644);
        if (fd < 0) continue;
        write(fd, data, sizeof(data));
        close(fd);
    }
    /* sync всего */
    sync();
    double t1 = now_sec();

    printf("%-28s %8.3f s   (%d files)\n", "Create small files", t1 - t0, SMALL_FILES);
    return 0;
}

/* ---------- Delete many small files ---------- */
static int delete_small_files(const char *dir)
{
    char path[256];

    double t0 = now_sec();
    for (int i = 0; i < SMALL_FILES; i++) {
        snprintf(path, sizeof(path), "%s/f%04d.txt", dir, i);
        unlink(path);
    }
    sync();
    double t1 = now_sec();

    printf("%-28s %8.3f s\n", "Delete small files", t1 - t0);
    return 0;
}

int main(int argc, char **argv)
{
    const char *test_dir = "/tmp";          /* по умолчанию на корневом FHFS */
    size_t total = (size_t)FILE_SIZE_MB * 1024 * 1024;
    char bigfile[256];
    char smalldir[256];

    if (argc > 1)
        test_dir = argv[1];                 /* можно передать путь к FAT32, например /mnt/usb */

    printf("=== Fexox FS Bench ===\n");
    printf("Test directory : %s\n", test_dir);
    printf("File size      : %d MB\n", FILE_SIZE_MB);
    printf("Buffer size    : %d KB\n\n", BUF_SIZE / 1024);

    snprintf(bigfile, sizeof(bigfile), "%s/bench_big.bin", test_dir);
    snprintf(smalldir, sizeof(smalldir), "%s/bench_small", test_dir);

    mkdir(smalldir, 0755);

    printf("--- Sequential ---\n");
    if (seq_write(bigfile, total) == 0)
        seq_read(bigfile, total);

    printf("\n--- Random 4K ---\n");
    random_write(bigfile, total / 4);       /* меньше объём, чтобы не ждать вечность */

    printf("\n--- Many small files ---\n");
    many_small_files(smalldir);
    delete_small_files(smalldir);

    /* чистим */
    unlink(bigfile);
    rmdir(smalldir);

    printf("\nDone.\n");
    return 0;
}