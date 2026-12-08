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
#define MOTIVATION_MESSAGE "tkt l'ensea ça se fait en 4 ans\n"  //message de motivation-maxing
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
    pid_t pid = fork(); // Crée un processus enfant pour exécuter la commande
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    if (pid == 0) {  // Processus enfant
        execlp(command, command, (char *)NULL); // Exécute la commande entrée par l'utilisateur
        perror(command);
        exit(EXIT_FAILURE);
    }
    int status; // Attends que le processus enfant se termine et récupère son statut de sortie
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        exit(EXIT_FAILURE);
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
    char command[COMMAND_BUFFER_SIZE]; // Buffer pour stocker la commande entrée par l'utilisateur

    display_welcome(); // Affiche le message de bienvenue
    while (1) {
        display_prompt();
        if (read_command(command, COMMAND_BUFFER_SIZE) == 0) { // Si l'utilisateur appuie sur Ctrl+D, quitte le shell
            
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
                execute_command(command); // Exécute la commande entrée par l'utilisateur
            }
        }
    }
    return EXIT_SUCCESS;
}

