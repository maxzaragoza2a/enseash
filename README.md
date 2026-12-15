# EnseaSH — ENSEA in the Shell

Micro shell written in C for the 2nd-year *Systems Programming* synthesis lab
(ENSEA, Computer Science major). `enseash` launches commands and displays their
exit code (or signal) and execution time in the prompt.

**Authors:** POUBLAN Lucas et ZARAGOZA Maxime
**Supervisor:** BERANGER Claire

---

## Build and run

Each question is a single self-contained C file, compiled directly with `gcc`:

```sh
gcc -Wall -Wextra -o enseash src/q6_complex_command.c   # latest version
./enseash
```

To try an earlier question, compile its file instead (e.g. `src/q4_sign.c`).
Requires a Linux environment (or WSL) with `gcc`.

## Repository layout

```
.
├── README.md                 <- this file, also the lab report
└── src/
    ├── q1_welcome.c          <- one self-contained file per question
    ├── q2_repl.c
    ├── q3_exit.c
    ├── q4_sign.c
    ├── q5_exetime.c
    ├── q6_complex_command.c
    └── ...
```

Each question has its own file, created by copying the previous one:

```sh
cp src/q1_welcome.c src/q2_repl.c
```

and is committed when the question is finished (`Q2: ...` commit message), so
both the file history and the git history show the progression. Only the `.c`
sources are versioned: compiled binaries are ignored by `.gitignore`.

## Coding rules followed

| Rule | How it is applied |
|---|---|
| Code in English | Identifiers and comments in English (user-facing messages follow the subject) |
| No magic numbers | Every constant is a `#define` (buffer sizes, messages, conversion factors) |
| Split into functions | `main` only orchestrates; each step is a short, well-named function |
| No duplicated code | Shared logic (writing a string, checking a syscall) lives in one helper |
| Syscall error checking | The return value of `read`, `write`, `fork`, `exec*` and `waitpid` is checked |
| No `printf`, no `system` | Output goes through `write`; commands run via `fork` + `execvp` |
| Safe strings | Only `strn*` functions from `string.h` (`strnlen`, `strncmp`, `strncat`) |

## Progress

**Done** = implemented and tested. **Validated** = checkpoint validated by the supervisor.

| Q | Feature | File | Done | Validated |
|---|---|---|---|---|
| 1 | Welcome message and prompt | `src/q1_welcome.c` | ✔ | ☐ |
| 2 | REPL: read and run a simple command | `src/q2_repl.c` | ✔ | ☐ |
| 3 | Exit with `exit` or `Ctrl+D` | `src/q3_exit.c` | ✔ | ☐ |
| 4 | Exit code / signal in the prompt *(checkpoint)* | `src/q4_sign.c` | ✔ | ☐ |
| 5 | Execution time with `clock_gettime` | `src/q5_exetime.c` | ✔ | ☐ |
| 6 | Commands with arguments *(checkpoint)* | `src/q6_complex_command.c` | ✔ | ☐ |
| 7 | Redirections `<` and `>` *(checkpoint)* | — | ☐ | ☐ |
| 8 | Pipe `\|` | — | ☐ | ☐ |
| 9 | Background jobs `&` | — | ☐ | ☐ |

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

**What was done:** the prompt shows how the previous command ended:
`enseash [exit:0] % ` for a normal exit, `enseash [sign:9] % ` when the command
was killed by a signal. Before any command, the prompt stays `enseash % `.

**Syscalls / macros:** `waitpid` fills `status`; `WIFEXITED` / `WEXITSTATUS`
give the exit code, `WIFSIGNALED` / `WTERMSIG` give the signal number.

**Design choices:**
- No global variables: `execute_command` returns a `struct command_status`
  (`kind` = none / exited / signaled, `value` = exit code or signal number).
  `main` keeps the previous one and passes it to `display_prompt`.
- Since `printf` is not allowed (and to stay safe, no `snprintf` either), the
  prompt is built piece by piece: `number_to_string` converts a number to text,
  and `append_to_prompt` adds each piece with `strncat`, bounded by the buffer
  size, so the prompt can never overflow.
- Built-in commands are compared with `strncmp(command, name, sizeof(name))`.
  `sizeof` counts the final `'\0'`, so only the exact word matches: `exitt` is
  not taken for `exit`.

**Difficulties:**
- The first version printed `enseash % [exit:0] % ` (the prompt text was
  repeated) and showed `[exit:0]` before any command had run. The prompt is now
  built from separate pieces, and the status is only added once a command ran.
- The work was done in parallel on two machines: the Q4 branch had to be pushed
  under its own name, fixed (a function using undefined constants broke Q2's
  build) and merged into `main`.

```
enseash % true
enseash [exit:0] % false
enseash [exit:1] % ls fichier_inexistant
ls: cannot access 'fichier_inexistant': No such file or directory
enseash [exit:2] % sleep 60          <- killed from another terminal: pkill -9 sleep
enseash [sign:9] %
```

### Q5 — Execution time

**What was done:** the prompt also shows how long the previous command took, in
milliseconds: `enseash [exit:0|10ms] % `.

**Syscall:** `clock_gettime(CLOCK_MONOTONIC, ...)`.

**Design choices:**
- `CLOCK_MONOTONIC` rather than `CLOCK_REALTIME`: the real-time clock can jump
  (NTP sync, manual change of the time), which would give wrong or even
  negative durations. The monotonic clock only moves forward.
- The clock is read **just before `fork`** and **just after `waitpid`
  returns**, in `execute_command`, so only the command itself is measured.
- `elapsed_milliseconds` converts each part separately:
  `(end.tv_sec - start.tv_sec) * 1000 + (end.tv_nsec - start.tv_nsec) / 1000000`.
  The nanosecond difference can be negative (e.g. from 1.9 s to 2.1 s), and the
  seconds part makes up for it: the result is still 200 ms. All factors are
  named constants, and the computation stays in integers (`long`).
- The duration is a new field `elapsed_ms` of `struct command_status`;
  `number_to_string` now takes a `long`.
- The built-in `motivation` command is timed too and reports `exit:0`.

**Difficulties:**
- The end time was first read inside `if (waitpid(...) == -1)`, i.e. only when
  `waitpid` failed. It is now read right after that error check.
- Two `struct timespec` cannot be subtracted with `-`: the computation has to be
  done field by field.

```
enseash % date
Tue Dec 15 10:35:10 CET 2026
enseash [exit:0|6ms] % motivation
tkt l'ensea ça se fait en 4 ans
enseash [exit:0|0ms] % false
enseash [exit:1|2ms] %
```

### Q6 — Commands with arguments

**What was done:** commands can now take arguments (`hostname -i`, `ls -l`,
`sleep 2`...).

**Syscall:** `execvp` replaces `execlp`.

**Design choices:**
- `split_command` cuts the line **in place**: it skips spaces, stores in
  `arguments[i]` a pointer to the start of each word, and replaces the space
  after each word with `'\0'`. No copy, no `strtok` (only `strn*` functions are
  allowed). Extra spaces are ignored: `"   ls    -l  "` gives `{"ls", "-l"}`.
- The array always ends with `NULL`, as `execvp` requires, and at most
  `MAX_NUMBER_ARG - 1` words are kept, so the array can never overflow.
- `execvp(arguments[0], arguments)`: the first word is the program, searched in
  the `PATH`; the whole array is passed to it as its `argv`.
- Built-in commands (`exit`, `motivation`) are recognised on the **first word**,
  so `   exit   ` also quits. A line with only spaces just shows the prompt
  again.

**Limits:** quotes are not interpreted (`echo "a b"` prints the quotes), and
words beyond the maximum are ignored.

```
enseash % hostname -i
127.0.1.1
enseash [exit:0|25ms] % ls -l README.md
-rwxrwxrwx 1 maxza maxza 10790 Dec 15 11:55 README.md
enseash [exit:0|21ms] % sleep 1
enseash [exit:0|1006ms] %      ls      -a     README.md
README.md
enseash [exit:0|12ms] %

### Q7 — Redirections

### Q8 — Pipe

### Q9 — Background execution

### Conclusion
