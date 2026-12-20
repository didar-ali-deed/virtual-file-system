#include "../include/vfs.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define INPUT_SIZE 256
#define MAX_TOKENS 4

static int split_input(char *line, char *tokens[], int capacity) {
    int count = 0;
    char *token = strtok(line, " \t\r\n");
    while (token != NULL) {
        if (count == capacity) return -1;
        tokens[count++] = token;
        token = strtok(NULL, " \t\r\n");
    }
    return count;
}
static int require_count(const char *command, int actual, int expected) {
    if (actual == expected) return 1;
    fprintf(stderr, "Incorrect number of arguments for %s.\n", command);
    return 0;
}
int main(void) {
    init_fs();
    if (root == NULL) {
        fprintf(stderr, "Unable to initialize the virtual file system.\n");
        return EXIT_FAILURE;
    }
    char line[INPUT_SIZE];
    char *args[MAX_TOKENS];
    for (;;) {
        printf("> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) break;
        if (strchr(line, '\n') == NULL && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            fprintf(stderr, "Input line is too long.\n");
            continue;
        }
        int argc = split_input(line, args, MAX_TOKENS);
        if (argc == 0) continue;
        if (argc < 0) {
            fprintf(stderr, "Too many arguments.\n");
            continue;
        }
        const char *cmd = args[0];
        if (strcmp(cmd, "exit") == 0) {
            if (require_count(cmd, argc, 1)) break;
        } else if (strcmp(cmd, "mkdir") == 0 && require_count(cmd, argc, 2)) mkdir_vfs(args[1]);
        else if (strcmp(cmd, "touch") == 0 && require_count(cmd, argc, 2)) touch_vfs(args[1]);
        else if (strcmp(cmd, "ls") == 0 && require_count(cmd, argc, 1)) ls_vfs();
        else if (strcmp(cmd, "cd") == 0 && require_count(cmd, argc, 2)) cd_vfs(args[1]);
        else if (strcmp(cmd, "pwd") == 0 && require_count(cmd, argc, 1)) pwd_vfs();
        else if (strcmp(cmd, "rmdir") == 0 && require_count(cmd, argc, 2)) rmdir_vfs(args[1]);
        else if (strcmp(cmd, "rm") == 0 && require_count(cmd, argc, 2)) rm_vfs(args[1]);
        else if (strcmp(cmd, "cp") == 0 && require_count(cmd, argc, 3)) cp_vfs(args[1], args[2]);
        else if (strcmp(cmd, "mv") == 0 && require_count(cmd, argc, 3)) mv_vfs(args[1], args[2]);
        else if (strcmp(cmd, "chmod") == 0 && require_count(cmd, argc, 3)) {
            char *end = NULL;
            errno = 0;
            unsigned long mode = strtoul(args[2], &end, 8);
            if (errno || end == args[2] || *end != '\0' || mode > 0777)
                fprintf(stderr, "Invalid permission mode; use octal such as 755.\n");
            else chmod_vfs(args[1], (int)mode);
        } else if (strcmp(cmd, "chown") == 0 && require_count(cmd, argc, 3)) chown_vfs(args[1], args[2]);
        else if (strcmp(cmd, "find") == 0 && require_count(cmd, argc, 2)) find_vfs(args[1]);
        else if (strcmp(cmd, "ln") == 0 && require_count(cmd, argc, 3)) ln_vfs(args[1], args[2]);
        else if (strcmp(cmd, "df") == 0 && require_count(cmd, argc, 1)) df_vfs();
        else if (strcmp(cmd, "du") == 0 && require_count(cmd, argc, 2)) du_vfs(args[1]);
        else if (strcmp(cmd, "save") == 0 && require_count(cmd, argc, 2)) save_fs(args[1]);
        else if (strcmp(cmd, "load") == 0 && require_count(cmd, argc, 2)) load_fs(args[1]);
        else if (strcmp(cmd, "exit") != 0) fprintf(stderr, "Unknown command: %s\n", cmd);
    }
    return EXIT_SUCCESS;
}
