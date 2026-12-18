#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>

void show_info(const char *name)
{
    struct timespec now;
    char clock[9];

    clock_gettime(CLOCK_REALTIME, &now);
    strftime(clock, sizeof clock, "%H:%M:%S",
             localtime(&now.tv_sec));

    printf("%s  PID=%d  PPID=%d  Time=%s:%03ld\n",
           name, getpid(), getppid(),
           clock, now.tv_nsec / 1000000);

    fflush(stdout);
}

int main(void)
{
    pid_t first = fork();

    if (first < 0) {
        perror("fork");
        return 1;
    }

    if (first == 0) {
        show_info("Child 1");
        sleep(2);
        return 0;
    }

    pid_t second = fork();

    if (second < 0) {
        perror("fork");
        wait(NULL);
        return 1;
    }

    if (second == 0) {
        show_info("Child 2");
        sleep(2);
        return 0;
    }

    show_info("Parent ");

    int result = system("ps -x");

    wait(NULL);
    wait(NULL);

    return result != 0;
}
