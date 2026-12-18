#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>

int main(int argc, char *argv[])
{
    if (argc != 4) {
        puts("Usage: ./sync_dirs Dir1 Dir2 N");
        return 1;
    }

    char *end;
    long n = strtol(argv[3], &end, 10);

    if (n < 1 || *end != '\0') {
        puts("Invalid N");
        return 1;
    }

    DIR *dir = opendir(argv[1]);
    if (!dir) {
        perror(argv[1]);
        return 1;
    }

    int active = 0;
    struct dirent *file;

    while ((file = readdir(dir)) != NULL) {
        char *name = file->d_name;
        char src[4096], dst[4096];

        if (snprintf(src, 4096, "%s/%s", argv[1], name) >= 4096)
            continue;

        if (snprintf(dst, 4096, "%s/%s", argv[2], name) >= 4096)
            continue;

        struct stat info;

        if (lstat(src, &info) != 0) continue;
        if (!S_ISREG(info.st_mode)) continue;
        if (access(dst, F_OK) == 0) continue;

        if (active == n) {
            wait(NULL);
            active--;
        }

        int pid = fork();

        if (pid < 0) {
            perror("fork");
            break;
        }

        if (pid > 0) {
            active++;
            continue;
        }

        FILE *in = fopen(src, "r");
        if (!in) {
            perror(src);
            return 1;
        }

        FILE *out = fopen(dst, "wx");
        if (!out) {
            perror(dst);
            return 1;
        }

        int c;
        long bytes = 0;

        while ((c = getc(in)) != EOF) {
            if (putc(c, out) == EOF) break;
            bytes++;
        }

        if (fclose(out) != 0 || ferror(in) || c != EOF) {
            puts("Copy failed");
            remove(dst);
            return 1;
        }

        fclose(in);

        if (chmod(dst, info.st_mode & 0777) != 0) {
            perror(dst);
            return 1;
        }

        printf("PID=%d  File=%s  Bytes=%ld\n",
               getpid(), name, bytes);

        return 0;
    }

    closedir(dir);

    while (active > 0) {
        wait(NULL);
        active--;
    }

    return 0;
}
