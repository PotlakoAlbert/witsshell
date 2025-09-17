#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <assert.h>
#include <fcntl.h>

// Built-in: exit
void builtin_exit() {
	exit(0);
}

// Built-in: cd <dir>
void builtin_cd(char **tokens, int token_count) {
	if (token_count != 2) {
		fprintf(stderr, "cd: expected 1 argument\n");
		return;
	}
	if (chdir(tokens[1]) != 0) {
		perror("cd");
	}
}

// Built-in: path [dir1 dir2 ...]
void builtin_path(char **tokens, int token_count) {
	// Clear current path list
	for (int i = 0; i < shell_paths_count; i++) shell_paths[i] = NULL;
	shell_paths_count = 0;
	// Add new paths
	for (int i = 1; i < token_count; i++) {
		shell_paths[shell_paths_count++] = strdup(tokens[i]);
	}
	shell_paths[shell_paths_count] = NULL;
}

// Stubs for other built-in commands (Linux shell built-ins)
void builtin_pwd() { char cwd[1024]; if (getcwd(cwd, sizeof(cwd))) printf("%s\n", cwd); else perror("pwd"); }
void builtin_clear() { printf("\033[H\033[J"); }
void builtin_export(char **tokens, int token_count) { if (token_count == 2) putenv(tokens[1]); else fprintf(stderr, "export: expected VAR=VALUE\n"); }
void builtin_unset(char **tokens, int token_count) { if (token_count == 2) unsetenv(tokens[1]); else fprintf(stderr, "unset: expected VAR\n"); }
void builtin_alias() { printf("alias: not implemented\n"); }
void builtin_unalias() { printf("unalias: not implemented\n"); }
void builtin_type() { printf("type: not implemented\n"); }
void builtin_help() { printf("help: not implemented\n"); }





#define MAX_TOKENS 100
#define MAX_PATH_LEN 1024


// Shell-maintained path list (initially /bin only)
char *shell_paths[100] = { "/bin", NULL };
int shell_paths_count = 1;

// Helper: Search for executable in shell-maintained PATHS
char *resolve_path(const char *command) {
	if (strchr(command, '/')) {
		// Command contains a slash, treat as path
		if (access(command, X_OK) == 0) {
			return strdup(command);
		} else {
			return NULL;
		}
	}
	for (int i = 0; shell_paths[i] != NULL; i++) {
		char fullpath[MAX_PATH_LEN];
		snprintf(fullpath, sizeof(fullpath), "%s/%s", shell_paths[i], command);
		if (access(fullpath, X_OK) == 0) {
			return strdup(fullpath);
		}
	}
	return NULL;
}

void echo(char *input){
	printf("%s", input);
}

int main(int MainArgc, char *MainArgv[]){
	char *input = NULL;
	size_t len = 0; // Buffer size
	ssize_t read;  // Number of characters read

	printf("witsshell> ");

	if (MainArgc == 1) {
		while (true) {
			read = getline(&input, &len, stdin);
			if (read != -1) {
				char *line = strdup(input);
				char *token;
				char *tokens[MAX_TOKENS];
				int token_count = 0;
				while ((token = strsep(&line, " \t\n")) != NULL) {
					if (*token == '\0') continue;
					tokens[token_count++] = token;
				}
				tokens[token_count] = NULL;

					if (token_count > 0) {
						// Built-in command check
						if (strcmp(tokens[0], "exit") == 0) {
							free(line);
							free(input);
							builtin_exit();
						} else if (strcmp(tokens[0], "cd") == 0) {
							builtin_cd(tokens, token_count);
						} else if (strcmp(tokens[0], "path") == 0) {
							builtin_path(tokens, token_count);
						} else if (strcmp(tokens[0], "pwd") == 0) {
							builtin_pwd();
						} else if (strcmp(tokens[0], "clear") == 0) {
							builtin_clear();
						} else if (strcmp(tokens[0], "export") == 0) {
							builtin_export(tokens, token_count);
						} else if (strcmp(tokens[0], "unset") == 0) {
							builtin_unset(tokens, token_count);
						} else if (strcmp(tokens[0], "alias") == 0) {
							builtin_alias();
						} else if (strcmp(tokens[0], "unalias") == 0) {
							builtin_unalias();
						} else if (strcmp(tokens[0], "type") == 0) {
							builtin_type();
						} else if (strcmp(tokens[0], "help") == 0) {
							builtin_help();
						} else {
							// Redirection support
							int redirect_idx = -1;
							for (int i = 0; i < token_count; i++) {
								if (strcmp(tokens[i], ">") == 0) {
									redirect_idx = i;
									break;
								}
							}
							char *outfile = NULL;
							if (redirect_idx != -1) {
								// Must be exactly one > and one filename
								if (redirect_idx != token_count - 2) {
									fprintf(stderr, "Redirection syntax error\n");
									free(line);
									continue;
								}
								outfile = tokens[redirect_idx + 1];
								tokens[redirect_idx] = NULL; // Truncate argv for execv
							}
							char *resolved = resolve_path(tokens[0]);
							if (resolved) {
								pid_t pid = fork();
								if (pid == 0) {
									if (outfile) {
										int fd = open(outfile, O_CREAT|O_TRUNC|O_WRONLY, 0666);
										if (fd < 0) {
											perror("open");
											_exit(1);
										}
										dup2(fd, STDOUT_FILENO);
										dup2(fd, STDERR_FILENO);
										close(fd);
									}
									execv(resolved, tokens);
									perror("execv");
									_exit(1);
								} else if (pid > 0) {
									int status;
									waitpid(pid, &status, 0);
								} else {
									perror("fork");
								}
								free(resolved);
							} else {
								fprintf(stderr, "%s: command not found\n", tokens[0]);
							}
						}
					}
					free(line);
			}
		}
    }
	else if (MainArgc == 2) {
		// Batch mode
		FILE *file = fopen(MainArgv[1], "r");
		if (file == NULL) {
			perror("Error opening file");
			return EXIT_FAILURE;
		}
		while ((read = getline(&input, &len, file)) != -1) {
			char *line = strdup(input);
			char *token;
			char *tokens[MAX_TOKENS];
			int token_count = 0;
			while ((token = strsep(&line, " \t\n")) != NULL) {
				if (*token == '\0') continue;
				tokens[token_count++] = token;
			}
			tokens[token_count] = NULL;

				if (token_count > 0) {
					// Built-in command check
					if (strcmp(tokens[0], "exit") == 0) {
						free(line);
						free(input);
						builtin_exit();
					} else if (strcmp(tokens[0], "cd") == 0) {
						builtin_cd(tokens, token_count);
					} else if (strcmp(tokens[0], "path") == 0) {
						builtin_path(tokens, token_count);
					} else if (strcmp(tokens[0], "pwd") == 0) {
						builtin_pwd();
					} else if (strcmp(tokens[0], "clear") == 0) {
						builtin_clear();
					} else if (strcmp(tokens[0], "export") == 0) {
						builtin_export(tokens, token_count);
					} else if (strcmp(tokens[0], "unset") == 0) {
						builtin_unset(tokens, token_count);
					} else if (strcmp(tokens[0], "alias") == 0) {
						builtin_alias();
					} else if (strcmp(tokens[0], "unalias") == 0) {
						builtin_unalias();
					} else if (strcmp(tokens[0], "type") == 0) {
						builtin_type();
					} else if (strcmp(tokens[0], "help") == 0) {
						builtin_help();
					} else {
						// Redirection support
						int redirect_idx = -1;
						for (int i = 0; i < token_count; i++) {
							if (strcmp(tokens[i], ">") == 0) {
								redirect_idx = i;
								break;
							}
						}
						char *outfile = NULL;
						if (redirect_idx != -1) {
							// Must be exactly one > and one filename
							if (redirect_idx != token_count - 2) {
								fprintf(stderr, "Redirection syntax error\n");
								free(line);
								continue;
							}
							outfile = tokens[redirect_idx + 1];
							tokens[redirect_idx] = NULL; // Truncate argv for execv
						}
						char *resolved = resolve_path(tokens[0]);
						if (resolved) {
							pid_t pid = fork();
							if (pid == 0) {
								if (outfile) {
									int fd = open(outfile, O_CREAT|O_TRUNC|O_WRONLY, 0666);
									if (fd < 0) {
										perror("open");
										_exit(1);
									}
									dup2(fd, STDOUT_FILENO);
									dup2(fd, STDERR_FILENO);
									close(fd);
								}
								execv(resolved, tokens);
								perror("execv");
								_exit(1);
							} else if (pid > 0) {
								int status;
								waitpid(pid, &status, 0);
							} else {
								perror("fork");
							}
							free(resolved);
						} else {
							fprintf(stderr, "%s: command not found\n", tokens[0]);
						}
					}
				}
				free(line);
		}
		fclose(file);
	}
	return(0);

}
