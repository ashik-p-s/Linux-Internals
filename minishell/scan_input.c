#include "shell.h"
#include<string.h>
#include<stdlib.h>

char *external_cmd[152];
int pid = 0;
int status = 0;
char input_str[100] = {0};

int insert_first(int pid, const char *cmd_str)
{
    Slist *new = malloc(sizeof(Slist));
    if(new == NULL)
    {
        perror("malloc");
        return 0;
    }

    new->pid = pid;
    strcpy(new->cmd,cmd_str);
    new->link = head;
    head = new;
    return 1;
}

void signal_handler(int signum)
{
    extern char prompt[];

    if(signum == SIGINT)
    {
        if(pid == 0)// if child is created then pid contain child pid.
        {    
            print_prompt(prompt);
        }
    }
    else if(signum == SIGTSTP)
    {
        if(pid == 0)
        {
            print_prompt(prompt);
        }
        else
        {
            //logging for inserting stopped process in sll->insert_first()
            if(insert_first(pid, input_str) != 1)
            {
                perror("insert_first");
                return ;
            }
        }
    }
    else if(signum == SIGCHLD)
    {
        /* Reap finished background children without blocking so they don't become zombies */
        waitpid(-1,&status,WNOHANG);
    }
}
void scan_input(char *prompt, char *input_str)
{
    signal(SIGINT, signal_handler);// for ctrl+C
    signal(SIGTSTP, signal_handler);// for ctrl + Z

    /* Register SIGCHLD so finished background processes trigger cleanup via waitpid(WNOHANG) */
    signal(SIGCHLD, signal_handler);
    
    extract_external_commands(external_cmd);

    while(1)
    {
        print_prompt(prompt);
        
        if(scanf(" %[^\n]",input_str) != 1)
        {
                int ch = getchar();
                if(ch == EOF)
                {
                    printf("\n");
                    break;
                }
                continue;
        }

        // check the inout str contains "PS1=" or not 
        // if it is 
        if(strncmp(input_str,"PS1=",4) == 0)
        {
            if(input_str[4] != ' ' && input_str[4] != '\0')
            {
                strcpy(prompt,input_str + 4);
            }
            else
            {
                printf(RED "%s: command not found\n" RESET,input_str);
                continue;
            }
        }
        else
        {
            // get the command alone(first word ls -l -> ls)
            char *cmd = get_command(input_str);
            // check if the cmd is external or internal
            int ret = check_command_type(cmd);

            if(ret == BUILTIN)
            {
                // execute internal commands
                execute_internal_commands(input_str);
            }
            else if(ret == EXTERNAL)
            {
                //logic for external command
		        pid = fork();

                if(pid > 0)
                {
                    //parent process
                    waitpid(pid,&status,WUNTRACED);
                }
                else if(pid == 0)
                {
                    //child process
                    signal(SIGINT,SIG_DFL);// inbtwn cmd execuion terminate and stop should work default 
                    signal(SIGTSTP,SIG_DFL);
                    execute_external_commands(input_str);
                }
                 else
                {
                    perror("fork");
                }
            }
            else
            {
                printf(RED "%s: command not found\n" RESET, input_str);
                continue;
            }
        }
        pid = 0;
    }     
}

    


