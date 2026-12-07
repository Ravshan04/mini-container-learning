#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mount.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <linux/prctl.h>
#include <sys/prctl.h>
#include <errno.h>
#include <signal.h>

static volatile sig_atomic_t container_child_pid = -1;

static void forward_signal(int signal_number){
	sig_atomic_t child = container_child_pid;
	if(child > 0){
		(void)kill((pid_t)child, signal_number);
	}
}

int main(int argc, char **argv)
{
    if (unshare(CLONE_NEWUTS | CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWNET | CLONE_NEWCGROUP)) {
        perror("unshare");
        return EXIT_FAILURE;
    }

    if (mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL) == -1) {
        perror("mount private");
        return EXIT_FAILURE;
    }

    if (sethostname("mini-box", 8) == -1) {
        perror("sethostname");
        return EXIT_FAILURE;
    }

    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (child == 0) {
        if (chroot("rootfs") == -1) {
            perror("chroot");
            _exit(EXIT_FAILURE);
        }

        if (chdir("/") == -1) {
            perror("chdir");
            _exit(EXIT_FAILURE);
        }

	if (mount("proc", "/proc", "proc",
		MS_NOSUID | MS_NOEXEC | MS_NODEV, NULL) == -1){
		perror("mount proc");
		_exit(EXIT_FAILURE);
	}

        if (mount("cgroup2", "/sys/fs/cgroup", "cgroup2",
                  MS_RDONLY | MS_NOSUID | MS_NOEXEC | MS_NODEV, NULL) == -1) {
            perror("mount cgroup2");
            _exit(EXIT_FAILURE);
        }

	if(prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) == -1){
		perror("prctl no_new_privs");
		_exit(EXIT_FAILURE);
	}

        char *default_args[] = {"/bin/busybox", "sh", NULL};
	char **command = argc > 1 ? &argv[1] : default_args;

	execv(command[0], command);
        perror("execv");
        _exit(EXIT_FAILURE);
    }

    container_child_pid = (sig_atomic_t)child;

    struct sigaction action = {0};
    action.sa_handler = forward_signal;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGINT, &action, NULL) == -1 ||
        sigaction(SIGTERM, &action, NULL) == -1) {
        perror("sigaction");
        (void)kill(child, SIGKILL);
        (void)waitpid(child, NULL, 0);
        return EXIT_FAILURE;
    }

    int status;
    pid_t waited;

    do{
	waited = waitpid(child, &status, 0);
      }while (waited == -1 && errno == EINTR);

    if (waited == -1) {
        perror("waitpid");
        return EXIT_FAILURE;
    }

    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }

    if(WIFSIGNALED(status)){
        return 128 + WTERMSIG(status);
    }

    return EXIT_FAILURE;
}
