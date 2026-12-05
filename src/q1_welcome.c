/*
 * EnseaSH - Question 1: welcome message and simple prompt.
 *
 * Expected behaviour:
 *   $ ./enseash
 *   Bienvenue dans le Shell ENSEA.
 *   Pour quitter, tapez 'exit'.
 *   enseash %
 *
 * Rules for the whole lab: no printf (use write), no system(),
 * only strn* functions from string.h, every syscall result checked.
 */

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* ---- Messages ----------------------------------------------------------- */

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "

/* ---- Limits ------------------------------------------------------------- */

/* Upper bound for strnlen on the messages above */
#define MAX_MESSAGE_LENGTH 256

/* ---- Helpers ------------------------------------------------------------ */

/*
 * Write a null-terminated string to standard output.
 * Exits the program if the write syscall fails.
 */
static void write_message(const char *message)
{
    /* TODO: compute the length with strnlen(message, MAX_MESSAGE_LENGTH),
     *       call write() on STDOUT_FILENO and handle a -1 return
     *       (perror + exit(EXIT_FAILURE)). */
    (void)message; /* remove once implemented */
}

/* ---- Shell steps -------------------------------------------------------- */

static void display_welcome(void)
{
    write_message(WELCOME_MESSAGE);
}

static void display_prompt(void)
{
    write_message(PROMPT);
}

int main(void)
{
    display_welcome();
    display_prompt();

    return EXIT_SUCCESS;
}
