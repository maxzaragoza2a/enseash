#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define EXIT_MESSAGE "NOOONNNN revient bebou :'( \n"
#define EXIT_COMMAND "exit"
#define MOTIVATION_COMMAND "motivation"
#define MOTIVATION_MESSAGE "tkt l'ensea ça se fait en 4 ans\n" // motivation-maxing message
#define MAX_MESSAGE_LENGTH 256
#define COMMAND_BUFFER_SIZE 128

// Prompt pieces: "enseash % " before any command, then "enseash [exit:0] % " or "enseash [sign:9] % "
#define PROMPT_NAME "enseash"
#define PROMPT_END " % "
#define EXIT_TAG " [exit:"
#define SIGNAL_TAG " [sign:"
#define TAG_END "]"
#define PROMPT_BUFFER_SIZE 64
#define NUMBER_BUFFER_SIZE 12 // enough for any int in decimal plus the terminating '\0'
#define DECIMAL_BASE 10

// How the previous command ended: nothing run yet, normal exit, or killed by a signal
enum status_kind { STATUS_NONE, STATUS_EXITED, STATUS_SIGNALED };

struct command_status {
    enum status_kind kind;
    int value; // exit code if STATUS_EXITED, signal number if STATUS_SIGNALED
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

// Writes the decimal form of a non-negative number into buffer (exit codes and signals are >= 0)
static void number_to_string(int number, char *buffer, size_t buffer_size)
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

// Runs the command in a child process and reports how it ended (exit code or signal)
static struct command_status execute_command(const char *command)
{
    struct command_status result = {STATUS_NONE, 0};

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    if (pid == 0) {
        execlp(command, command, (char *)NULL);
        perror(command); // only reached if execlp failed
        exit(EXIT_FAILURE);
    }

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        exit(EXIT_FAILURE);
    }

    if (WIFEXITED(status)) {
        result.kind = STATUS_EXITED;
        result.value = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        result.kind = STATUS_SIGNALED;
        result.value = WTERMSIG(status);
    }
    return result;
}

static void motivation(void)
{
    write_message(MOTIVATION_MESSAGE); // display the motivation message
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

int main(void)
{
    char command[COMMAND_BUFFER_SIZE]; // buffer holding the command typed by the user
    struct command_status previous = {STATUS_NONE, 0};

    display_welcome(); // display the welcome message
    while (1) {
        display_prompt(&previous);
        if (read_command(command, COMMAND_BUFFER_SIZE) == 0) { // Ctrl+D (end of input) quits the shell
            display_exit_message();
            break;
        }

        if (command[0] == '\0') {
            continue; // empty line: just show the prompt again
        }
        if (is_command(command, EXIT_COMMAND, sizeof(EXIT_COMMAND))) {
            display_exit_message();
            break;
        }
        if (is_command(command, MOTIVATION_COMMAND, sizeof(MOTIVATION_COMMAND))) {
            motivation();
        } else {
            previous = execute_command(command); // run the command typed by the user
        }
    }
    return EXIT_SUCCESS;
}
