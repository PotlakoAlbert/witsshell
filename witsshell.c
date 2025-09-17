#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <assert.h>
#include <fcntl.h>
#ifndef STDERR_FILENO
#define STDERR_FILENO 2
#endif

#define MAX_TOKENS 100
#define MAX_PATH_LEN 1024


char *shell_paths[100] = { "/bin", NULL };
int shell_paths_count = 1;

char error_message[30] = "An error has occurred\n";
void print_error() {
	write(STDERR_FILENO, error_message, strlen(error_message));
}



void builtin_exit(char **tokens, int token_count) {
	if (token_count != 1) {
		print_error();
		return;
	}
	exit(0);
}


void builtin_cd(char **tokens, int token_count) {
	if (token_count != 2) {
		print_error();
		return;
	}
	if (chdir(tokens[1]) != 0) {
		print_error();
	}
}


void builtin_path(char **tokens, int token_count) {
	for (int i = 0; i < shell_paths_count; i++) shell_paths[i] = NULL;
	shell_paths_count = 0;
	for (int i = 1; i < token_count; i++) {
		shell_paths[shell_paths_count++] = strdup(tokens[i]);
	}
	shell_paths[shell_paths_count] = NULL;
}


void builtin_pwd() { char cwd[1024]; if (getcwd(cwd, sizeof(cwd))) printf("%s\n", cwd); else perror("pwd"); }
void builtin_clear() { printf("\033[H\033[J"); }
void builtin_export(char **tokens, int token_count) { if (token_count == 2) putenv(tokens[1]); else print_error(); }
void builtin_unset(char **tokens, int token_count) { if (token_count == 2) unsetenv(tokens[1]); else print_error(); }
void builtin_alias() { printf("alias: not implemented\n"); }
void builtin_unalias() { printf("unalias: not implemented\n"); }
void builtin_type() { printf("type: not implemented\n"); }
void builtin_help() { printf("help: not implemented\n"); }


int tokenize_command(char *input, char **tokens) {
    int token_count = 0;
    char *p = input;
    char current_token[1024];
    int pos = 0;
    
    while (*p) {
        if (*p == ' ' || *p == '\t' || *p == '\n') {
            if (pos > 0) {
                current_token[pos] = '\0';
                tokens[token_count++] = strdup(current_token);
                pos = 0;
            }
            while (*p == ' ' || *p == '\t' || *p == '\n') p++;
        } else if (*p == '>') {
            if (pos > 0) {
                current_token[pos] = '\0';
                tokens[token_count++] = strdup(current_token);
                pos = 0;
            }

            tokens[token_count++] = strdup(">");
            p++;
        } else {
            current_token[pos++] = *p++;
        }
    }
    

    if (pos > 0) {
        current_token[pos] = '\0';
        tokens[token_count++] = strdup(current_token);
    }
    
    tokens[token_count] = NULL;
    return token_count;
}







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

	if (MainArgc != 1 && MainArgc != 2) {
		print_error();
		exit(1);
	}

	if (MainArgc == 2) {
		FILE *file = fopen(MainArgv[1], "r");
		if (file == NULL) {
			print_error();
			exit(1);
		}
		fclose(file); // We'll reopen it below as in the original code
	}

	if (MainArgc == 1) {
		printf("witsshell> ");
		while (true) {
			read = getline(&input, &len, stdin);
			if (read != -1) {
				char *input_line = strdup(input);
				char *saveptr = NULL;
				char *cmd = strtok_r(input_line, "&", &saveptr);
				pid_t pids[100];
				int pid_count = 0;
				while (cmd) {
					// Remove leading/trailing whitespace
					while (*cmd == ' ' || *cmd == '\t' || *cmd == '\n') cmd++;
					char *end = cmd + strlen(cmd) - 1;
					while (end > cmd && (*end == ' ' || *end == '\t' || *end == '\n')) *end-- = '\0';
					if (*cmd == '\0') { cmd = strtok_r(NULL, "&", &saveptr); continue; }

					char *tokens[MAX_TOKENS];
					int token_count = tokenize_command(cmd, tokens);
					tokens[token_count] = NULL;

					if (token_count == 0) {
						print_error();
						cmd = strtok_r(NULL, "&", &saveptr);
						continue;
					}
					if (token_count > 0) {
						// Built-in command check (only run in main process, not parallelized)
						if (strcmp(tokens[0], "exit") == 0) {
							builtin_exit(tokens, token_count);
							if (token_count == 1) {
								// Free allocated tokens
								for (int i = 0; i < token_count; i++) free(tokens[i]);
								free(input_line);
								free(input);
								exit(0);
							}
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
							int redirect_idx = -1;
							for (int i = 0; i < token_count; i++) {
								if (strcmp(tokens[i], ">") == 0) {
									redirect_idx = i;
									break;
								}
							}
							char *outfile = NULL;
							if (redirect_idx != -1) {
								if (redirect_idx == 0 || redirect_idx != token_count - 2) {
									print_error();
									for (int i = 0; i < token_count; i++) free(tokens[i]);
									cmd = strtok_r(NULL, "&", &saveptr);
									continue;
								}
								outfile = tokens[redirect_idx + 1];
								tokens[redirect_idx] = NULL;
							}
							char *resolved = resolve_path(tokens[0]);
							if (resolved) {
								pid_t pid = fork();
								if (pid == 0) {
									if (outfile) {
										int fd = open(outfile, O_CREAT|O_TRUNC|O_WRONLY, 0666);
										if (fd < 0) {
											print_error();
											_exit(1);
										}
										dup2(fd, STDOUT_FILENO);
										dup2(fd, STDERR_FILENO);
										close(fd);
									}
									execv(resolved, tokens);
									print_error();
									_exit(1);
								} else if (pid > 0) {
									pids[pid_count++] = pid;
								} else {
									print_error();
								}
								free(resolved);
							} else {
								print_error();
							}
						}
						for (int i = 0; i < token_count; i++) {
							free(tokens[i]);
						}
					}
					cmd = strtok_r(NULL, "&", &saveptr);
				}
				for (int i = 0; i < pid_count; i++) {
					waitpid(pids[i], NULL, 0);
				}
				free(input_line);
				printf("witsshell> ");
			}
		}
	}
	else if (MainArgc == 2) {
		// Batch mode
		FILE *file = fopen(MainArgv[1], "r");
		if (file == NULL) {
			print_error();
			exit(1);
		}
		while ((read = getline(&input, &len, file)) != -1) {
			// Remove trailing newline if present
			if (input[strlen(input) - 1] == '\n') {
				input[strlen(input) - 1] = '\0';
			}
			
			char *tokens[MAX_TOKENS];
			int token_count = tokenize_command(input, tokens);

			if (token_count == 0) {
				print_error();
				continue;
			}
			if (token_count > 0) {
				if (strcmp(tokens[0], "exit") == 0) {
					builtin_exit(tokens, token_count);
					if (token_count == 1) {
						for (int i = 0; i < token_count; i++) free(tokens[i]);
						free(input);
						exit(0);
					}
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
					int redirect_idx = -1;
					for (int i = 0; i < token_count; i++) {
						if (strcmp(tokens[i], ">") == 0) {
							redirect_idx = i;
							break;
						}
					}
					char *outfile = NULL;
					if (redirect_idx != -1) {
						if (redirect_idx == 0 || redirect_idx != token_count - 2) {
							print_error();
							for (int i = 0; i < token_count; i++) free(tokens[i]);
							continue;
						}
						outfile = tokens[redirect_idx + 1];
						tokens[redirect_idx] = NULL;
					}
					char *resolved = resolve_path(tokens[0]);
					if (resolved) {
						pid_t pid = fork();
						if (pid == 0) {
							if (outfile) {
								int fd = open(outfile, O_CREAT|O_TRUNC|O_WRONLY, 0666);
								if (fd < 0) {
									print_error();
									_exit(1);
								}
								dup2(fd, STDOUT_FILENO);
								dup2(fd, STDERR_FILENO);
								close(fd);
							}
							execv(resolved, tokens);
							print_error();
							_exit(1);
						} else if (pid > 0) {
							int status;
							waitpid(pid, &status, 0);
						} else {
							print_error();
						}
						free(resolved);
					} else {
						print_error();
					}
				}
			}
			for (int i = 0; i < token_count; i++) {
				free(tokens[i]);
			}
		}
		fclose(file);
	}
	return(0);

}
