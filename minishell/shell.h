#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdio_ext.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>

#define BUILTIN		1
#define EXTERNAL	2
#define NO_COMMAND  3

#define RED     "\x1b[1;31m"
#define GREEN   "\x1b[1;32m"
#define YELLOW  "\x1b[33m"
#define BLUE    "\x1b[1;34m"
#define MAGENTA "\x1b[35m"
#define CYAN    "\x1b[36m"
#define RESET   "\x1b[0m"

typedef struct input_string{
    int pid;
    char cmd[25];
    struct input_string *link;
} Slist;

//Shared global across files
extern Slist *head;
extern char *external_cmd[152];
extern int ext_cmd_count;
extern int pid;//if no child process ,value is 0.cmd execution then child is created.
extern int status; //used in echo $$ 
extern char input_str[100];////Store the commands given by user which is to be executed.


/* Core shell & command functions */
void print_prompt(const char *prompt);
void scan_input(char *prompt, char *input_string);
char *get_command(char *input_string);
void copy_change(char *prompt, char *input_string);
int check_command_type(char *command);
void echo(char *input_string, int status);
void execute_internal_commands(char *input_string);
void execute_external_commands(char *input_string);
void signal_handler(int sig_num);
void extract_external_commands(char **external_commands);

/* Job list functions */
int insert_first(int pid, const char *cmd_str);
void print_list(void);
int delete_first(void);

#endif