#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/wait.h>

#define PATH_SIZE 4096

static int write_text(const char *path, const char *text)
{
    int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd == -1) {
        perror(path);
        return -1;
    }

    size_t length = strlen(text);
    ssize_t written = write(fd, text, length);
    if (written != (ssize_t)length) {
        perror(path);
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

static int join_path(char *out, size_t cap, const char *parent, const char *name){
	int n = snprintf(out, cap, "%s/%s", parent, name);
	if(n<0 || (size_t)n >= cap){
		fprintf(stderr, "path juda uzun\n");
		return -1;
	}
	return 0;
}

static int run_minibox_in_cgroup(const char *box, int argc, char **argv)
{
    int gate[2];
    if (pipe(gate) == -1) {
        perror("pipe");
        return -1;
    }

    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        close(gate[0]);
        close(gate[1]);
        return -1;
    }

    if (child == 0) {
        close(gate[1]);

	char token;
	if(read(gate[0], &token, 1) != 1){
		_exit(EXIT_FAILURE);
	}
	close(gate[0]);

        char *minibox_argv[argc + 1];
	minibox_argv[0] = "./minibox";
	
	for (int i = 1; i < argc; i++){
		minibox_argv[i] = argv[i];
	}
	minibox_argv[argc] = NULL;

        execv(minibox_argv[0], minibox_argv);
        perror("execv minibox");
        _exit(EXIT_FAILURE);
    }

    close(gate[0]);

    char path[PATH_SIZE];
    char value[64];

    if (join_path(path, sizeof(path), box, "cgroup.procs") == -1) {
        close(gate[1]);
        waitpid(child, NULL, 0);
        return -1;
    }

    snprintf(value, sizeof(value), "%ld\n", (long)child);
    if (write_text(path, value) == -1) {
        close(gate[1]);
        waitpid(child, NULL, 0);
        return -1;
    }

    if (write(gate[1], "x", 1) != 1) {
        perror("write gate");
        close(gate[1]);
        waitpid(child, NULL, 0);
        return -1;
    }
    close(gate[1]);

    int status;
    if (waitpid(child, &status, 0) == -1) {
        perror("waitpid");
        return -1;
    }

    return WIFEXITED(status) ? WEXITSTATUS(status) : EXIT_FAILURE;
}

int main(int argc, char **argv)
{
    char line[PATH_SIZE];
    char base[PATH_SIZE];
    int found = 0;

    FILE *file = fopen("/proc/self/cgroup", "r");
    if (file == NULL) {
        perror("fopen /proc/self/cgroup");
        return EXIT_FAILURE;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        if (strncmp(line, "0::", 3) == 0) {
            line[strcspn(line, "\n")] = '\0';
            if (snprintf(base, sizeof(base), "/sys/fs/cgroup%s",
                         line + 3) >= (int)sizeof(base)) {
                fprintf(stderr, "cgroup path juda uzun\n");
                fclose(file);
                return EXIT_FAILURE;
            }
            found = 1;
            break;
        }
    }
    fclose(file);

    if (!found) {
        fprintf(stderr, "cgroup v2 yo‘li topilmadi\n");
        return EXIT_FAILURE;
    }

    char manager[PATH_SIZE];
    char box[PATH_SIZE];
    char path[PATH_SIZE];
    char value[64];

    if (join_path(manager, sizeof(manager), base, "manager") == -1) {
        return EXIT_FAILURE;
    }
    if (mkdir(manager, 0755) == -1) {
        perror("mkdir manager");
        return EXIT_FAILURE;
    }

    if (join_path(path, sizeof(path), manager, "cgroup.procs") == -1) {
        return EXIT_FAILURE;
    }
    snprintf(value, sizeof(value), "%ld\n", (long)getpid());
    if (write_text(path, value) == -1) {
        return EXIT_FAILURE;
    }

    if (join_path(path, sizeof(path), base, "cgroup.subtree_control") == -1) {
        return EXIT_FAILURE;
    }
    if (write_text(path, "+memory +pids\n") == -1) {
        return EXIT_FAILURE;
    }

    if (join_path(box, sizeof(box), base, "box") == -1) {
        return EXIT_FAILURE;
    }
    if (mkdir(box, 0755) == -1) {
        perror("mkdir box");
        return EXIT_FAILURE;
    }

    if (join_path(path, sizeof(path), box, "memory.max") == -1) {
        return EXIT_FAILURE;
    }
    if (write_text(path, "67108864\n") == -1) {
        return EXIT_FAILURE;
    }

    if (join_path(path, sizeof(path), box, "pids.max") == -1) {
        return EXIT_FAILURE;
    }
    if (write_text(path, "16\n") == -1) {
        return EXIT_FAILURE;
    }

    printf("Limitli cgroup yaratildi: %s\n", box);
    return run_minibox_in_cgroup(box, argc, argv);
}


