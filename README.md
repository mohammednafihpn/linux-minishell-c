# Linux Minishell (`msh`)

A custom Unix/Linux command-line shell implemented in C, built around POSIX process management, dynamic N-process piping, asynchronous signal handling, job control, and output redirection.

Designed to demonstrate low-level Linux systems programming fundamentals (`fork`, `execvp`, `waitpid`, `pipe`, `dup`/`dup2`, `signal`, and linked-list process tracking) relevant to embedded Linux, firmware, and systems engineering roles.

---

## Key Features & Edge-Case Validations

* **Interactive REPL & Custom `PS1=` Prompt**
  * Displays an ANSI color-coded prompt (`minishell$: `) and safely re-prompts on empty input (`Enter`).
  * Supports dynamic prompt customization via `PS1=NEW_PROMPT`.
  * **Validation:** Rejects whitespace immediately after `=` or inside the prompt string (e.g., `PS1 = foo` or `PS1=my shell` prints an error instead of corrupting the prompt).
* **Built-in Commands & Special Variables**
  * `cd [dir]` — Changes directory via `chdir()`; bare `cd` navigates to `$HOME`.
  * `pwd` — Prints the current working directory via `getcwd()`.
  * `exit` — Cleanly terminates the shell session.
  * `echo $?` — Reports the exit status of the last foreground command (`WEXITSTATUS`) or signal termination code (`128 + WTERMSIG`).
  * `echo $$` — Prints the PID of the running `msh` instance (`getpid()`).
  * `echo $SHELL` — Displays the absolute executable path resolved at startup from `/proc/self/exe`.
* **Signal Handling (`SIGINT`, `SIGTSTP`, `SIGCHLD`)**
  * `Ctrl+C` (`SIGINT`) — Terminates the active foreground child process; if idle at the prompt, cleanly prints a new prompt without exiting the shell.
  * `Ctrl+Z` (`SIGTSTP`) — Stops the active foreground child process and records it in the job queue as `Stopped`. Prevents duplicate entries when re-stopping a job previously resumed via `fg` by checking `find_by_pid()` first.
  * `SIGCHLD` — Asynchronously reaps terminated background children using `waitpid(-1, &bg_status, WNOHANG)` to prevent zombie processes, removes them from the job queue via `delete_by_pid()`, and reports their exit status (`Done (exit status: X)`) or terminating signal.
* **Job Control & Background Execution (`jobs`, `fg`, `bg`, `&`)**
  * `cmd &` — Launches external commands directly in the background without blocking the shell prompt.
  * `jobs` — Lists all active background and stopped processes with PID, live state (`Running` / `Stopped`), and command name.
  * `bg` — Resumes the most recent stopped job via `SIGCONT` and transitions its state to `Running` while keeping it visible in `jobs` until `SIGCHLD` reaps it.
  * `fg` / `fg <pid>` — Resumes either the most recent job (`fg`) or a specific job by PID (`fg <pid>`) in the foreground and waits for completion or another stop signal (`WUNTRACED`). Validates missing/invalid PIDs (`fg: job not found`).
* **Dynamic N-Process Pipelines (`|`)**
  * Supports arbitrary multi-stage pipelines (e.g., `ls | wc`, `ls -l /dev | grep tty | wc -l`) by dynamically creating pipes and child processes, chaining `stdout` to `stdin` via `dup2()`, and reaping all pipeline stages.
* **Output Redirection (`>` and `>>`)**
  * Supports both overwrite (`>`) and append (`>>`) redirection with `open()` (`O_WRONLY | O_CREAT | O_TRUNC` or `O_APPEND`, mode `0644`) and `dup2()`.
  * Works for **external commands** (e.g., `ls > file.txt`) prior to `execvp()` and **built-in commands** (e.g., `pwd >> file.txt`) by saving and restoring `STDOUT_FILENO` via `dup()`/`dup2()`.
* **ANSI Color-Coded Terminal Output**
  * Color-codes prompts, job states, directory paths, and error messages for fast visual scanning.

---

## Core System Calls & Data Structures

### System Calls Used
* **Process Lifecycle:** `fork()`, `execvp()`, `wait()`, `waitpid()` (`WUNTRACED`, `WNOHANG`), `exit()`, `getpid()`
* **Signal Management:** `signal()`, `kill()` (`SIGCONT`, `SIGINT`, `SIGTSTP`, `SIGCHLD`)
* **File I/O & Redirection:** `open()`, `close()`, `dup()`, `dup2()`, `pipe()`, `readlink()` (`/proc/self/exe`)
* **Environment & Directory:** `chdir()`, `getcwd()`, `getenv()`, `setenv()`

### Data Structures
* **Job Queue (Singly Linked List — `input_t`):**
  ```c
  typedef struct input
  {
      int pid;
      char cmd[25];
      char state[15]; // "Stopped" or "Running"
      struct input *link;
  } input_t;
