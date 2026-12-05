# EnseaSH — ENSEA in the Shell

Micro shell written in C for the 2nd-year *Systems Programming* synthesis lab
(ENSEA, Computer Science major). `enseash` launches commands and displays their
exit code (or signal) and execution time in the prompt.

**Authors:** _Name 1_ — _Name 2_
**Supervisor:** _Name_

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

### Q2 — REPL

### Q3 — Exit handling

### Q4 — Exit code and signal

### Q5 — Execution time

### Q6 — Commands with arguments

### Q7 — Redirections

### Q8 — Pipe

### Q9 — Background execution

### Conclusion
