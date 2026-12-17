# Linux Minishell (`msh`) in C

> **Status:** Source code upload and documentation in progress.

A minimalistic command-line shell (`msh`) written in C for Linux to demonstrate core systems programming concepts including process creation, inter-process communication, signal handling, and job control.

## Planned & Implemented Features
* **Customizable Prompt (`PS1`):** Supports changing the default `minishell$: ` / `msh>` prompt via `PS1=NEW_PROMPT` while rejecting invalid whitespace around `=`.
* **Built-in Commands:** Implements `cd`, `pwd`, and `exit` directly inside the shell process.
* **External Command Execution:** Uses `fork()`, `execvp()`, and `waitpid()` with `WUNTRACED` to run external Linux binaries and wait for foreground completion.
* **Special Variables:** Supports `echo $?` (last command exit status), `echo $$` (shell PID), and `echo $SHELL` (resolved executable path via `readlink("/proc/self/exe")`).
* **Signal Handling:** Handles `SIGINT` (`Ctrl+C`) and `SIGTSTP` (`Ctrl+Z`) so foreground processes respond cleanly while the shell remains active.
* **Job Control:** Implements `jobs`, `fg`, and `bg` using a singly linked list to track stopped jobs, `SIGCONT` to resume execution, and `SIGCHLD` with non-blocking `waitpid(-1, &status, WNOHANG)` to reap background children.
* **Multi-Process Piping:** Dynamically parses `|` tokens and chains commands across child processes using `pipe()` and `dup2()`.

## Next Steps
- [ ] Upload clean source files (`main.c`, `shell.h`, `scan_input.c`, `commands.c`, `external_cmd.txt`) and `Makefile`
- [ ] Add build instructions, architecture overview, and sample terminal output
