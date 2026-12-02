#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[])
{
    pid_t pid = fork();
    printf("%s\n", argv[0]);
    if (pid == 0)
    { // child process
        static char *argv[] = {"echo", "Foo", NULL};
        execv("/bin/echo", argv);
        exit(127); // only if execv fails
    }
    else
    {                       // pid!=0; parent process
        waitpid(pid, 0, 0); /* wait for child exit */
    }
    return 0;
}
