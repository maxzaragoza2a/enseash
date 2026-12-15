#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define EXIT_MESSAGE "NOOONNNN revient bebou :'( \n"
#define EXIT_COMMAND "exit"
#define MOTIVATION_COMMAND "motivation"
#define MOTIVATION_MESSAGE "tkt l'ensea ça se fait en 4 ans\n" // motivation-maxing message
#define MAX_MESSAGE_LENGTH 256
#define COMMAND_BUFFER_SIZE 128
#define MAX_NUMBER_ARG 32
#define SEPARATION_CHAR ' ' // words of a command are separated by spaces

// Prompt pieces: "enseash % " before any command, then "enseash [exit:0|10ms] % " or "enseash [sign:9|5ms] % "
#define PROMPT_NAME "enseash"
#define PROMPT_END " % "
#define EXIT_TAG " [exit:"
#define SIGNAL_TAG " [sign:"
#define TAG_END "]"
#define TIME_SEPARATOR "|"
#define TIME_UNIT "ms"
#define PROMPT_BUFFER_SIZE 64
#define NUMBER_BUFFER_SIZE 21 // enough for any long in decimal (up to 20 characters) plus the '\0'
#define DECIMAL_BASE 10

// Time unit conversions used to turn a struct timespec into milliseconds
#define MILLISECONDS_PER_SECOND 1000L
#define NANOSECONDS_PER_MILLISECOND 1000000L

// How the previous command ended: nothing run yet, normal exit, or killed by a signal
enum status_kind { STATUS_NONE, STATUS_EXITED, STATUS_SIGNALED };

struct command_status {
    enum status_kind kind;
    int value; // exit code if STATUS_EXITED, signal number if STATUS_SIGNALED
    long elapsed_ms; // execution time of the command, in milliseconds
};

static void write_message(const char *message)
{
    size_t message_length = strnlen(message, MAX_MESSAGE_LENGTH);
    ssize_t bytes_written = write(STDOUT_FILENO, message, message_length);
    if (bytes_written == -1) {
        perror("write");
        exit(EXIT_FAILURE);
    }
}

static void display_welcome(void)
{
    write_message(WELCOME_MESSAGE);
}

// Writes the decimal form of a non-negative number into buffer (exit codes, signals and durations are >= 0)
static void number_to_string(long number, char *buffer, size_t buffer_size)
{
    char reversed_digits[NUMBER_BUFFER_SIZE];
    size_t digit_count = 0;

    do {
        reversed_digits[digit_count++] = (char)('0' + number % DECIMAL_BASE);
        number /= DECIMAL_BASE;
    } while (number > 0 && digit_count < NUMBER_BUFFER_SIZE - 1);

    size_t i = 0;
    while (i < digit_count && i < buffer_size - 1) {
        buffer[i] = reversed_digits[digit_count - 1 - i];
        i++;
    }
    buffer[i] = '\0';
}

// Appends text to prompt without ever overflowing the prompt buffer
static void append_to_prompt(char *prompt, const char *text)
{
    size_t used = strnlen(prompt, PROMPT_BUFFER_SIZE);
    strncat(prompt, text, PROMPT_BUFFER_SIZE - used - 1);
}

static void display_prompt(const struct command_status *previous)
{
    char prompt[PROMPT_BUFFER_SIZE] = PROMPT_NAME;

    if (previous->kind != STATUS_NONE) {
        char number[NUMBER_BUFFER_SIZE];
        number_to_string(previous->value, number, sizeof(number));

        append_to_prompt(prompt, previous->kind == STATUS_EXITED ? EXIT_TAG : SIGNAL_TAG);
        append_to_prompt(prompt, number);

        // execution time of the previous command, e.g. "|10ms"
        char time_text[NUMBER_BUFFER_SIZE];
        number_to_string(previous->elapsed_ms, time_text, sizeof(time_text));
        append_to_prompt(prompt, TIME_SEPARATOR);
        append_to_prompt(prompt, time_text);
        append_to_prompt(prompt, TIME_UNIT);

        append_to_prompt(prompt, TAG_END);
    }
    append_to_prompt(prompt, PROMPT_END);
    write_message(prompt);
}

static ssize_t read_command(char *command, size_t size)
{
    ssize_t bytes_read = read(STDIN_FILENO, command, size - 1); // get the command typed by the user
    if (bytes_read == -1) {
        perror("read");
        exit(EXIT_FAILURE);
    }
    command[bytes_read] = '\0'; // Add a null character at the end of the string to terminate it correctly
    if (bytes_read > 0 && command[bytes_read - 1] == '\n') {
        command[bytes_read - 1] = '\0'; // Remove the newline character at the end of the command
    }
    return bytes_read;
}

// Time between start and end in milliseconds. Each field is converted separately, so a negative
// nanosecond difference (e.g. 1.9 s -> 2.1 s) is compensated by the seconds part.
static long elapsed_milliseconds(const struct timespec *start, const struct timespec *end)
{
    long seconds_part = (long)(end->tv_sec - start->tv_sec) * MILLISECONDS_PER_SECOND;
    long nanoseconds_part = (end->tv_nsec - start->tv_nsec) / NANOSECONDS_PER_MILLISECOND;
    return seconds_part + nanoseconds_part;
}

// Runs the command in a child process and reports how it ended (exit code or signal).
// arguments is the NULL-terminated word list built by split_command, e.g. {"ls", "-l", NULL}:
// arguments[0] is the program to run, the following words are its arguments.
static struct command_status execute_command(char *const arguments[])
{
    struct command_status result = {STATUS_NONE, 0, 0};

    struct timespec start_time;
    struct timespec end_time;

    clock_gettime(CLOCK_MONOTONIC, &start_time); // Start measuring time
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    if (pid == 0) {
        execvp(arguments[0], arguments); // searches the program in PATH and passes it all the words
        perror(arguments[0]);            // only reached if execvp failed
        exit(EXIT_FAILURE);
    }

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        exit(EXIT_FAILURE);
    }
    clock_gettime(CLOCK_MONOTONIC, &end_time); // Stop measuring time

    if (WIFEXITED(status)) {
        result.kind = STATUS_EXITED;
        result.value = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        result.kind = STATUS_SIGNALED;
        result.value = WTERMSIG(status);
    }

    result.elapsed_ms = elapsed_milliseconds(&start_time, &end_time);

    return result;
}

// Built-in command: it always succeeds (exit code 0) and is timed like an external command
static struct command_status motivation(void)
{
    struct command_status result = {STATUS_EXITED, 0, 0};
    struct timespec start_time;
    struct timespec end_time;

    clock_gettime(CLOCK_MONOTONIC, &start_time);
    write_message(MOTIVATION_MESSAGE); // display the motivation message
    clock_gettime(CLOCK_MONOTONIC, &end_time);

    result.elapsed_ms = elapsed_milliseconds(&start_time, &end_time);
    return result;
}

static void display_exit_message(void)
{
    write_message(EXIT_MESSAGE);
}

// sizeof includes the '\0', so strncmp only matches the exact word, not a longer one like "exitt"
static int is_command(const char *command, const char *name, size_t name_size)
{
    return strncmp(command, name, name_size) == 0;
}

// Splits the line into words, in place: each space after a word is replaced by '\0' and
// arguments[i] points to the start of word i. The list always ends with NULL, as execvp expects.
// Extra spaces are skipped, so "ls    -l" gives {"ls", "-l", NULL}. Returns the number of words.
static size_t split_command(char *line, char *arguments[], size_t max_arguments)
{
    size_t word_count = 0;
    char *cursor = line;

    while (*cursor != '\0' && word_count < max_arguments - 1) { // keep one slot for the final NULL
        // skip the spaces in front of the next word
        while (*cursor == SEPARATION_CHAR) {
            cursor++;
        }
        if (*cursor == '\0') {
            break; // only spaces were left
        }

        arguments[word_count] = cursor; // a new word starts here
        word_count++;

        // walk to the end of this word
        while (*cursor != SEPARATION_CHAR && *cursor != '\0') {
            cursor++;
        }
        if (*cursor == SEPARATION_CHAR) {
            *cursor = '\0'; // end the word here
            cursor++;
        }
    }
    arguments[word_count] = NULL;
    return word_count;
}

int main(void)
{
    char command[COMMAND_BUFFER_SIZE]; // buffer holding the command typed by the user
    char *arguments[MAX_NUMBER_ARG];   // words of the command, e.g. {"ls", "-l", NULL}
    struct command_status previous = {STATUS_NONE, 0, 0};

    display_welcome(); // display the welcome message
    while (1) {
        display_prompt(&previous);
        if (read_command(command, COMMAND_BUFFER_SIZE) == 0) { // Ctrl+D (end of input) quits the shell
            display_exit_message();
            break;
        }

        if (split_command(command, arguments, MAX_NUMBER_ARG) == 0) {
            continue; // empty line or only spaces: just show the prompt again
        }
        // built-in commands are recognised by their first word, so "exit  " still quits the shell
        if (is_command(arguments[0], EXIT_COMMAND, sizeof(EXIT_COMMAND))) {
            display_exit_message();
            break;
        }
        if (is_command(arguments[0], MOTIVATION_COMMAND, sizeof(MOTIVATION_COMMAND))) {
            previous = motivation();
        } else {
            previous = execute_command(arguments); // run the command typed by the user
        }
    }
    return EXIT_SUCCESS;
}
