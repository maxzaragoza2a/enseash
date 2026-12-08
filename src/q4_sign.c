#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
#define EXIT_MESSAGE "NOOONNNN revient bebou :'( \n"
#define EXIT_COMMAND "exit"
#define MOTIVATION_MESSAGE "tkt l'ensea ça se fait en 4 ans\n"  // motivation-maxing message
#define MAX_MESSAGE_LENGTH 256
#define COMMAND_BUFFER_SIZE 128

static int last_exit_code = 0;
static int last_signal = 0;
static int last_was_signal = 0; /* 0 = exit, 1 = signal */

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

static void display_prompt(void)
{
    char prompt_buf[128];

    if (last_was_signal) {
        snprintf(prompt_buf, sizeof(prompt_buf), "%s[sign:%d] %% ", PROMPT, last_signal);
    } else {
        snprintf(prompt_buf, sizeof(prompt_buf), "%s[exit:%d] %% ", PROMPT, last_exit_code);
    }
    write_message(prompt_buf);
}

static ssize_t read_command(char *command, size_t size)
{
    ssize_t bytes_read = read(STDIN_FILENO, command, size - 1);  //récupère la commande entrée par l'utilisateur
    if (bytes_read == -1) {
        perror("read");
        exit(EXIT_FAILURE);
    }
    command[bytes_read] = '\0';  // Ajoute un caractère nul à la fin de la chaîne pour la terminer correctement
    if (bytes_read > 0 && command[bytes_read - 1] == '\n') {
        command[bytes_read - 1] = '\0';  // Supprime le caractère de nouvelle ligne à la fin de la commande
    }
    return bytes_read;
}

static void execute_command(const char *command)
{
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    if (pid == 0) {
        execlp(command, command, (char *)NULL);
        perror(command);
        exit(EXIT_FAILURE);
    }

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        exit(EXIT_FAILURE);
    }

    if (WIFEXITED(status)) {
        last_was_signal = 0;
        last_exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        last_was_signal = 1;
        last_signal = WTERMSIG(status);
    }
}

static void motivation(void)
{
    write_message(MOTIVATION_MESSAGE); // Affiche le message de motivation
}

static void exit_shell(void)
{
    write_message(EXIT_COMMAND);
}

static void display_exit_message(void)
{
    write_message(EXIT_MESSAGE);
}

int main(void)
{
    char command[COMMAND_BUFFER_SIZE]; // buffer holding the command typed by the user

    display_welcome(); // display the welcome message
    while (1) {
        display_prompt();
        if (read_command(command, COMMAND_BUFFER_SIZE) == 0) { // if the user presses Ctrl+D, quit the shell
            
            display_exit_message();
            break;
        }

        else if (command[0] != '\0') {
            if (strcmp(command, "motivation") == 0) {
                motivation();  
            } 
            else if (strcmp(command, EXIT_COMMAND)==0) {
                display_exit_message();
                break;
            }
            else {
                execute_command(command); // run the command typed by the user
            }
        }
    }
    return EXIT_SUCCESS;
}
