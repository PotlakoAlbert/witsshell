# 🐚 COMS3010A — Shell Project Guide  

**University of the Witwatersrand · School of Computer Science & Applied Mathematics**  
**Course:** Operating Systems (COMS3010A)  
**Project:** Witsshell — A Simple Unix-like Shell  

---

## 1. Description  
Implement a simple Unix-like command line interpreter called **`witsshell`**.  

- In **interactive mode**, the shell prints a prompt (e.g., `witsshell>`) and waits for user input.  
- In **batch mode**, the shell reads commands from a file without printing a prompt.  

The shell repeatedly:  
1. Prompts (or reads from file).  
2. Parses the command.  
3. Executes it in a child process using `fork()` and `execv()`.  
4. Waits for completion.  

The program exits cleanly on the built-in command `exit`.  

---

## 2. Program Specifications  

- Runs in a loop, reading commands with `getline()`.  
- Interactive mode → `./witsshell`  
- Batch mode → `./witsshell <batchfile>`  
- Any other argument count → print error + exit code 1.  

**Main Loop Sketch**  
```c
// Interactive mode
while (running) {
  printf("witsshell> ");
  if (getline(&line, &len, stdin) != -1) {
    // parse & dispatch
  } else { exit(0); }
}

// Batch mode
while (getline(&line, &len, fp) != -1) {
  // parse & dispatch
}

// EOF in either mode: exit(0)
