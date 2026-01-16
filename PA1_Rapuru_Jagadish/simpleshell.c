#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>

#define MAX_INPUT_SIZE 1024
#define MAX_ARGS 64
#define PATH_MAX 1024

int parseInput(char *input, char splitWords[][500], int maxWords) {
    int arg_count = 0;
    char *token = strtok(input, " \t\n");
    while (token != NULL && arg_count < maxWords - 1) {
        strcpy(splitWords[arg_count], token);
        arg_count++;
        token = strtok(NULL, " \t\n");
    }
    splitWords[arg_count][0] = '\0';
    return arg_count;
}

void changeDirectories(const char *path) {
    char current_dir[PATH_MAX];
    if (getcwd(current_dir, sizeof(current_dir)) == NULL) {
        fprintf(stderr, "Error retrieving current directory: %s\n", strerror(errno));
        return;
    }
    printf("Current directory: %s\n", current_dir);
    printf("Changing to: %s\n", path);
    if (chdir(path) == -1) {
        fprintf(stderr, "chdir Failed: %s\n", strerror(errno));
    } else {
        printf("Successfully changed directory.\n");
    }
    if (getcwd(current_dir, sizeof(current_dir)) == NULL) {
        fprintf(stderr, "Error retrieving new directory after change: %s\n", strerror(errno));
    } else {
        printf("New current directory: %s\n", current_dir);
    }
}

int redirect_io(const char *file, int flags, int target_fd) {
    int file_descriptor = open(file, flags, 0666);
    if (file_descriptor == -1) {
        fprintf(stderr, "File open failed for I/O redirection: %s\n", strerror(errno));
        return -1;
    }  
    if (dup2(file_descriptor, target_fd) == -1) {
        fprintf(stderr, "Failed to duplicate file descriptor: %s\n", strerror(errno));
        close(file_descriptor);
        return -1;
    }
    close(file_descriptor);
    return 0;
}

int executeCommand(char * const* enteredCommand, const char* infile, const char* outfile) {
    pid_t pid = fork();
    if (pid == -1) {
        fprintf(stderr, "fork Failed: %s\n", strerror(errno));
        return -1;
    } else if (pid == 0) {
        if (infile && redirect_io(infile, O_RDONLY, STDIN_FILENO) == -1) {
            exit(EXIT_FAILURE);
        }

        if (outfile && redirect_io(outfile, O_WRONLY | O_CREAT | O_TRUNC, STDOUT_FILENO) == -1) {
            exit(EXIT_FAILURE);
        }

        execvp(enteredCommand[0], enteredCommand);
        fprintf(stderr, "exec Failed: %s\n", strerror(errno));
        _exit(EXIT_FAILURE);
    } else {
        int status;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
            fprintf(stderr, "Child process exited with error status: %d\n", WEXITSTATUS(status));
        }
        return WEXITSTATUS(status);
    }
}

int main() {
    char input[MAX_INPUT_SIZE];
    char splitWords[MAX_ARGS][500];
    char *args[MAX_ARGS];
    char current_dir[PATH_MAX];
    while (1) {
        if (getcwd(current_dir, sizeof(current_dir)) != NULL) {
            printf("jrapuru:%s$ ", current_dir);
        } else {
            printf("jrapuru:$ ");
        }
      
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;  
        }
        
        int arg_count = parseInput(input, splitWords, MAX_ARGS);
        if (arg_count == 0) continue;  

        for (int i = 0; i < arg_count; i++) {
            args[i] = splitWords[i];
        }
        args[arg_count] = NULL;

        if (strcmp(args[0], "exit") == 0) {
            break;
        } else if (strcmp(args[0], "cd") == 0) {
            if (arg_count == 2) {
                changeDirectories(args[1]);
            } else {
                fprintf(stderr, "Path Not Formatted Correctly!\n");
            }
        } else {
            const char *input_file = NULL;
            const char *output_file = NULL;
           
            for (int i = 0; i < arg_count; i++) {
                if (strcmp(args[i], "<") == 0 && i + 1 < arg_count) {
                    input_file = args[i + 1];
                    args[i] = NULL;
                } else if (strcmp(args[i], ">") == 0 && i + 1 < arg_count) {
                    output_file = args[i + 1];
                    args[i] = NULL;
                }
            }
          
            executeCommand(args, input_file, output_file);
        }
    }
    return 0;
}