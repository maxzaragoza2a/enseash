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
    write_message(PROMPT);
}

static ssize_t read_command(char *command, size_t size)
{
    ssize_t bytes_read = read(STDIN_FILENO, command, size - 1);  // get the command typed by the user
    if (bytes_read == -1) {
        perror("read");
        exit(EXIT_FAILURE);
    }
    command[bytes_read] = '\0';  // add a null byte to properly terminate the string
    if (bytes_read > 0 && command[bytes_read - 1] == '\n') {
        command[bytes_read - 1] = '\0';  // remove the trailing newline from the command
    }
    return bytes_read;
}

static void execute_command(const char *command)
{
    pid_t pid = fork(); // create a child process to run the command
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    if (pid == 0) {  // child process
        execlp(command, command, (char *)NULL); // run the command typed by the user
        perror(command);
        exit(EXIT_FAILURE);
    }
    int status; // wait for the child to finish and get its exit status
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        exit(EXIT_FAILURE);
    }
}

static void motivation(void)
{
    write_message(MOTIVATION_MESSAGE); // display the motivation message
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

