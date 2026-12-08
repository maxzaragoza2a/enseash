# EnseaSH — ENSEA in the Shell

Micro shell written in C for the 2nd-year *Systems Programming* synthesis lab
(ENSEA, Computer Science major). `enseash` launches commands and displays their
exit code (or signal) and execution time in the prompt.

**Authors:** POUBLAN Lucas et ZARAGOZA Maxime
**Supervisor:** BERANGER Claire

---

## Build and run

```sh
make            # build every question (bin/q1, bin/q2, ...) and link ./enseash to the latest
./enseash       # run the latest version
make run Q=3    # run the version of question 3
make check      # rebuild with AddressSanitizer + UBSan
make clean
```

Requires a Linux environment (or WSL) with `gcc` and `make`.

## Repository layout

```
.
├── Makefile
├── README.md          <- this file, also the lab report
└── src/
    ├── q1_welcome.c   <- one self-contained file per question
    ├── q2_repl.c
    └── ...
```

Each question has its own file, created by copying the previous one:

```sh
cp src/q1_welcome.c src/q2_repl.c
```

and is committed when the question is finished (`Q2: ...` commit message), so
both the file history and the git history show the progression.

## Coding rules followed

| Rule | How it is applied |
|---|---|
| Code in English | Identifiers and comments in English (user-facing messages follow the subject) |
| No magic numbers | Every constant is a `#define` (buffer sizes, messages, conversion factors) |
| Split into functions | `main` only orchestrates; each step is a short, well-named function |
| No duplicated code | Shared logic (writing a string, checking a syscall) lives in one helper |
| Syscall error checking | Every `read`, `write`, `fork`, `exec*`, `wait*`, `open`, `dup2`, `pipe`, `clock_gettime` return value is checked |
| No `printf`, no `system` | Output goes through `write`; commands run via `fork` + `execvp` |
| Safe strings | Only `strn*` functions from `string.h` |

## Progress

`✔` = checkpoint validated by the supervisor.

| Q | Feature | File | Status |
|---|---|---|---|
| 1 | Welcome message and prompt | `src/q1_welcome.c` | ☐ |
| 2 | REPL: read and run a simple command | `src/q2_repl.c` | ☐ |
| 3 | Exit with `exit` or `Ctrl+D` | `src/q3_exit.c` | ☐ |
| 4 | Exit code / signal in the prompt *(checkpoint)* | `src/q4_status.c` | ☐ |
| 5 | Execution time with `clock_gettime` | `src/q5_time.c` | ☐ |
| 6 | Commands with arguments *(checkpoint)* | `src/q6_args.c` | ☐ |
| 7 | Redirections `<` and `>` *(checkpoint)* | `src/q7_redirect.c` | ☐ |
| 8 | Pipe `\|` | `src/q8_pipe.c` | ☐ |
| 9 | Background jobs `&` | `src/q9_background.c` | ☐ |

---

## Report

_For each question: what was done, the syscalls used, design choices,
difficulties and how they were solved, and a short terminal capture._

### Q1 — Welcome message and prompt

**What was done:** the shell prints a welcome message, then the prompt
`enseash % `.

**Syscalls:** `write` on `STDOUT_FILENO`.

**Design choices:** since `printf` is not allowed, all output goes through one
helper, `write_message`. It computes the length with `strnlen` (bounded by
`MAX_MESSAGE_LENGTH`), calls `write`, and stops the program with `perror` if
`write` returns `-1`. `display_welcome` and `display_prompt` only call this
helper, so the `write` logic is written once.

**Difficulties:** `perror` is declared in `<stdio.h>`. Without this include, the
build failed because of `-Werror`. Including `<stdio.h>` is allowed: only
`printf` is forbidden.

```
$ ./enseash
Bienvenue dans le Shell ENSEA.
Pour quitter, tapez 'exit'.
enseash %
```

### Q2 — REPL

**What was done:** a read–eval–print loop. The shell reads a command, runs it,
then shows the prompt again.

**Syscalls:** `read`, `fork`, `execlp`, `waitpid`.

**Design choices:**
- `read_command` reads at most `COMMAND_BUFFER_SIZE - 1` bytes. This keeps
  room for the `'\0'`, which `read` does not add. It then replaces the
  trailing `'\n'`; otherwise `execlp` would look for a program named `"date\n"`.
- `execute_command` forks. The child replaces itself with the command using
  `execlp`, which searches the `PATH`. The parent waits for that child with
  `waitpid`. The child's `status` is kept for Q4.
- If `execlp` returns, the command was not found. The child prints the error
  and calls `exit(EXIT_FAILURE)`, so it never goes back into the shell loop.
  Without this, two shells would read the keyboard at the same time.
- An empty line runs nothing. If `read` returns `0` (end of input), the loop
  stops, so the shell does not loop forever on an empty prompt.
- Extra feature: a built-in `motivation` command, handled by the shell itself
  before any `fork`.

**Limits:** `execlp` takes no arguments here (that comes in Q6). A line longer
than the buffer is read in two parts.

```
enseash % date
Tue Dec  8 11:01:08 CET 2026
enseash % hostname
EliteBook2Max
enseash % foo
foo: No such file or directory
enseash %
```

### Q3 — Exit handling

**What was done:** the shell quits when the user types `exit` or presses
<kbd>Ctrl</kbd>+<kbd>D</kbd>, and prints a goodbye message.

**Design choices:**
- `exit` is a built-in command. It is compared with the input **before**
  `execute_command`, because no program called `exit` exists for `execlp` to
  run. This comparison works because `read_command` already removed the `'\n'`.
- <kbd>Ctrl</kbd>+<kbd>D</kbd> closes the input, so `read` returns `0`. This
  is the end-of-input case already handled in Q2; it now also prints the
  goodbye message.

**Difficulty:** an early version called `read_command` a second time in the
loop to test for `exit`. This read a new line and skipped every other command.
The fix: read once per loop, then test the buffer.

```
enseash % exit
NOOONNNN revient bebou :'(
$
```

### Q4 — Exit code and signal

### Q5 — Execution time

### Q6 — Commands with arguments

### Q7 — Redirections

### Q8 — Pipe

### Q9 — Background execution

### Conclusion
