#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/wait.h>

void fn_pwd() {
    char buf_dir[1024];
    if (getcwd(buf_dir, sizeof(buf_dir)) != NULL) {
        printf("%s\n", buf_dir);
    } else {
        perror("pwd");
    }
}

void fn_cd(char **parts) {
    if (parts[1] == NULL) {
        fprintf(stderr, "cd: missing operand\n");
        return;
    }
    if (chdir(parts[1]) != 0) {
        perror("cd");
    }
}

void fn_mkdir(char **parts) {
    if (parts[1] == NULL) {
        fprintf(stderr, "mkdir: missing operand\n");
        return;
    }
    if (mkdir(parts[1], 0755) != 0) {
        perror("mkdir");
    }
}

void fn_rmdir(char **parts) {
    if (parts[1] == NULL) {
        fprintf(stderr, "rmdir: missing operand\n");
        return;
    }
    if (rmdir(parts[1]) != 0) {
        perror("rmdir");
    }
}

void fn_ls(char **parts) {
    char path_buf[1024];
    if (parts[1] != NULL) {
        strncpy(path_buf, parts[1], sizeof(path_buf) - 1);
        path_buf[sizeof(path_buf) - 1] = '\0';
    } else if (getcwd(path_buf, sizeof(path_buf)) == NULL) {
        perror("ls");
        return;
    }

    DIR *dp = opendir(path_buf);
    if (!dp) {
        perror("opendir");
        return;
    }

    struct dirent *ent;
    int first = 1;
    while ((ent = readdir(dp)) != NULL) {
        if (ent->d_name[0] != '.') {
            if (!first) printf("  ");
            if (strchr(ent->d_name, ' '))
                printf("'%s'", ent->d_name);
            else
                printf("%s", ent->d_name);
            first = 0;
        }
    }
    printf("\n");
    closedir(dp);
}

void fn_cp(char **parts) {
    if (parts[1] == NULL || parts[2] == NULL) {
        fprintf(stderr, "Usage: cp <source_file> <destination_file>\n");
        return;
    }

    int fd_r = open(parts[1], O_RDONLY);
    if (fd_r < 0) {
        perror("Error opening source file");
        return;
    }

    int fd_w = open(parts[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_w < 0) {
        perror("Error opening/creating destination file");
        close(fd_r);
        return;
    }

    char buf_chunk[1024];
    ssize_t n_r, n_w;
    while ((n_r = read(fd_r, buf_chunk, sizeof(buf_chunk))) > 0) {
        n_w = write(fd_w, buf_chunk, n_r);
        if (n_w != n_r) {
            perror("Error writing to destination file");
            close(fd_r);
            close(fd_w);
            return;
        }
    }

    if (n_r < 0) {
        perror("Error reading from source file");
    }

    close(fd_r);
    close(fd_w);
}

void fn_pipe(char **parts) {
    int cnt = 0;
    while (parts[cnt] != NULL) cnt++;

    int n = 0;
    char ***cmds = NULL;
    int st = 0;
    for (int i = 0; i <= cnt; i++) {
        if (i == cnt || strcmp(parts[i], "|") == 0) {
            int c = i - st;
            if (c > 0) {
                cmds = realloc(cmds, (n + 1) * sizeof(char **));
                cmds[n] = malloc((c + 1) * sizeof(char *));
                for (int j = 0; j < c; j++) {
                    cmds[n][j] = strdup(parts[st + j]);
                }
                cmds[n][c] = NULL;
                n++;
            }
            st = i + 1;
        }
    }

    int prev = -1;
    for (int i = 0; i < n; i++) {
        int fd[2];
        if (i < n - 1) pipe(fd);

        pid_t pid = fork();
        if (pid == 0) {
            if (prev != -1) {
                dup2(prev, STDIN_FILENO);
                close(prev);
            }
            if (i < n - 1) {
                dup2(fd[1], STDOUT_FILENO);
                close(fd[0]);
                close(fd[1]);
            }
            for (int j = 0; cmds[i][j] != NULL; j++) {
                if (strcmp(cmds[i][j], "<") == 0) {
                    int in_fd = open(cmds[i][j+1], O_RDONLY);
                    if (in_fd < 0) { perror("open"); exit(1); }
                    dup2(in_fd, STDIN_FILENO);
                    close(in_fd);
                    cmds[i][j] = NULL;
                }
                else if (strcmp(cmds[i][j], ">") == 0) {
                    int out_fd = open(cmds[i][j+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    if (out_fd < 0) { perror("open"); exit(1); }
                    dup2(out_fd, STDOUT_FILENO);
                    close(out_fd);
                    cmds[i][j] = NULL;
                }
                else if (strcmp(cmds[i][j], ">>") == 0) {
                    int out_fd = open(cmds[i][j+1], O_WRONLY | O_CREAT | O_APPEND, 0644);
                    if (out_fd < 0) { perror("open"); exit(1); }
                    dup2(out_fd, STDOUT_FILENO);
                    close(out_fd);
                    cmds[i][j] = NULL;
                }
            }

            execvp(cmds[i][0], cmds[i]);
            perror("execvp");
            exit(1);
        }

        if (prev != -1) close(prev);
        if (i < n - 1) {
            close(fd[1]);
            prev = fd[0];
        }
    }

    for (int i = 0; i < n; i++) wait(NULL);
    for (int i = 0; i < n; i++) {
        for (int j = 0; cmds[i][j] != NULL; j++) {
            free(cmds[i][j]);
        }
        free(cmds[i]);
    }
    free(cmds);
}

void fn_split(char *line, char **parts) {
    while (*line != '\0') {
        while ((*line == ' ') || (*line == '\t'))
            *line++ = '\0';

        *parts++ = line;

        while ((*line != '\0') && (*line != ' ') && (*line != '\t'))
            line++;
    }
    *parts = NULL;
}

void fn_exec(char **parts) {
    int pid, st;

    if (strcmp(parts[0], "exit") == 0)
        exit(0);

    if (strcmp(parts[0], "cd") == 0) {
        fn_cd(parts);
        return;
    }
    for (int i = 0; parts[i] != NULL; i++) {
        if (strcmp(parts[i], "|") == 0 ||
            strcmp(parts[i], "<") == 0 ||
            strcmp(parts[i], ">") == 0 ||
            strcmp(parts[i], ">>") == 0) {
            fn_pipe(parts);
            return;
        }
    }
    if ((pid = fork()) < 0) {
        perror("fork");
        exit(1);
    }

    if (pid == 0) {
        if (strcmp(parts[0], "pwd") == 0) {
            fn_pwd();
            exit(0);
        }
        if (strcmp(parts[0], "mkdir") == 0) {
            fn_mkdir(parts);
            exit(0);
        }
        if (strcmp(parts[0], "rmdir") == 0) {
            fn_rmdir(parts);
            exit(0);
        }
        if (strcmp(parts[0], "ls") == 0) {
            fn_ls(parts);
            exit(0);
        }
        if (strcmp(parts[0], "cp") == 0) {
            fn_cp(parts);
            exit(0);
        }

        execvp(*parts, parts);
        fprintf(stderr, "%s: No such command found\n", parts[0]);
        exit(0);
    }

    while (wait(&st) != pid);
}

int main(void) {
    char line[1024];
    char *parts[64];
    char cwd[1024];

    int saved_stdin = dup(STDIN_FILENO);

    system("clear");
    while (1) {

        dup2(saved_stdin, STDIN_FILENO);

        printf("23CS01004_MyShell:");
        if (getcwd(cwd, sizeof(cwd)) != NULL)
            printf("%s", cwd);
        printf(">> ");

        memset(line, 0, sizeof(line));
        if (!fgets(line, sizeof(line), stdin)) break;
        line[strcspn(line, "\n")] = 0;

        if (strlen(line) == 0) continue;

        fn_split(line, parts);
        fn_exec(parts);
    }
    return 0;
}
