#include "shell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

/* Builtin commands list */
char *builtins[] = {
    "echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
    "set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
    "exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help",
    "jobs", "fg", "bg", NULL
};

//helper fucntion to print
void print_prompt(const char *prompt) 
{
    char pwd[200];

    if (getcwd(pwd, sizeof(pwd)) != NULL) 
    {
        printf(GREEN "%s:"RESET BLUE "%s$ " RESET, prompt, pwd);
    } 
    else 
    {
        printf(GREEN "%s$ " RESET, prompt);
    }
    fflush(stdout);
}

void extract_external_commands(char **external_commands)
{
    // step 1-> open a file in read mode
    FILE *fp = fopen("external_cmd.txt", "r");
    if (fp == NULL)
    {
        perror("fopen");
        return;
    }

    char buf[256];
    int row = 0;

    // step 2-> read the content till \n
    while (fgets(buf, sizeof(buf), fp) != NULL && row < 152)
    {
        buf[strcspn(buf, "\n")] = '\0';

        // step 3-> take the length of the command
        size_t len = strlen(buf);

        // step 4-> allocate a column memory based on the length
        external_commands[row] = malloc(len + 1);

        // step 5-> store the command in external_cmd[][].
        strcpy(external_commands[row], buf);
        row++;
    }
    ext_cmd_count = row;
    fclose(fp);
}

//fetch only the first command (ls -l we need only ls ) and return address
char *get_command(char *input_str)
{
    if (input_str == NULL)
    {
        return NULL;
    }

    // Start at index 0 and scan forward until a space (' ') or string end ('\0')
    int i = 0;
    while (input_str[i] != ' ' && input_str[i] != '\0')
    {
        i++;
    }

    char *ptr = malloc(i + 1);
    if (ptr == NULL)
    {
        return NULL;
    }

    // Copy the first 'i' characters into the new buffer without touching input_str
    memcpy(ptr, input_str, (size_t)i);
    ptr[i] = '\0';
    return ptr;
}

int check_command_type(char *cmd)
{
	//IF compare and check if cmd[] matches with builtins[][]
	if(cmd == NULL || cmd[0] == '\0')
	{
		return NO_COMMAND;
	}

	for (int i = 0; builtins[i] != NULL; i++)
    {
        if (strcmp(cmd, builtins[i]) == 0)
        {
            return BUILTIN;
        }
    }

    // 2. Check external commands 2D/pointer array
    for (int i = 0; i < ext_cmd_count; i++)
    {
        if (external_cmd[i] != NULL && strcmp(cmd, external_cmd[i]) == 0)
        {
            return EXTERNAL;
        }
    }

    // 3. Not found in either list
    return NO_COMMAND;
}

// print stopped jobs stored in SLL
void print_list(void)
{
    if(head == NULL)
    {
        printf(YELLOW "No stopped jobs\n" RESET);
        return;
    }

    Slist *temp = head;
    while(temp != NULL)
    {
        printf(CYAN "[%d]" RESET "Stopped     %s\n",temp->pid,temp->cmd);
        temp = temp->link;
    }
}

//Removes and frees the first node from head
int delete_first(void)
{
    if(head == NULL)
    {
        return 0;
    }

    Slist *temp = head;
    head = head->link;
    free(temp);
    return 1;
}

void execute_internal_commands(char *input_str)
{   
    if(input_str == NULL)
    {
        return ;
    }
    
    //1.cd

    if(strncmp(input_str,"cd",2) == 0 && (input_str[2] == '\0' || input_str[2] == ' '))
    {
        if (input_str[2] == '\0')
        {
            char *home = getenv("HOME");
            if (home != NULL && chdir(home) != 0)
            {
                perror(RED "cd" RESET);
            }
        }
    	else if(chdir(input_str + 3) != 0)
        {
            perror(RED "cd" RESET);
        } 
    }

	// 2.pwd
    else if(strncmp(input_str,"pwd",3) == 0 && (input_str[3] == '\0' || input_str[3] == ' '))
    {

		char buff[100];
		if(getcwd(buff,sizeof(buff)) != NULL)
        {
            printf("%s\n",buff);
        }
        else
        {
            perror(RED "pwd" RESET);
        }
    }


	// 3.exit
	else if(strncmp(input_str,"exit",4) == 0 && (input_str[4] == '\0' || input_str[4] == ' '))
    {
		exit(0);	
    }

    //4. echo $$ -> give current process id 
    else if(strcmp(input_str,"echo $$") == 0 )
    {
        printf("%d\n",getpid());
    }

    //5. echo $? -> // gives both normal and abnormal termination signal back.
    else if(strcmp(input_str,"echo $?") == 0)
    {
        printf("%d\n",WIFEXITED(status) ? WEXITSTATUS(status) : status);
    }

    //6. echo $SHELL -> prints the path of the shell.
    else if(strcmp(input_str,"echo $SHELL") == 0)
    {
        char *sh = getenv("SHELL");
        printf("%s\n",sh ? sh : "");
    }

    //7. jobs -> print all stopped processes
    else if(strcmp(input_str, "jobs") == 0)
    {
        print_list();
    }

    /* 8. fg -> resume stopped job in foreground and delete from list */
    else if(strcmp(input_str, "fg") == 0)
    {
        if(head == NULL)
        {
            printf(YELLOW "fg : no current jobs\n" RESET);
            return;
        }

        int job_pid = head->pid;
        printf("%s\n",head->cmd);
        pid = job_pid;

        if(kill(job_pid,SIGCONT) < 0)// continue the stopped process
        {
            perror("kill");
            if(errno == ESRCH)
            {
                delete_first();
            }
            pid = 0;
            return ;
        }

        waitpid(pid,&status,WUNTRACED);
        if(!WIFSTOPPED(status))
        {
            delete_first();
        }
        pid = 0;
    }

    /* 9. bg -> resume stopped job in background and delete from list */
    else if(strcmp(input_str, "bg") == 0)
    {
        if(head == NULL)
        {
            printf(YELLOW "bg: no current job\n" RESET);
            return;
        }
        
        int job_pid = head->pid;
        printf("[%d] %s &\n", head->pid, head->cmd);
        if (kill(job_pid, SIGCONT) < 0)
        {
            perror(RED "kill" RESET);
            if(errno == ESRCH)
            {
                delete_first();
            }
            return;
        }

        signal(SIGCHLD, signal_handler);
        if(waitpid(head->pid, &status, WNOHANG) > 0)
        {
            delete_first();
        }
    }
    else
    {
        printf(YELLOW "Command under development\n" RESET);
    }
}


void execute_external_commands(char *input_str)
{
    if(input_str == NULL || input_str[0] == '\0')
    {
        return ;
    }

   // Step 1: Tokenize 1D input_str[] into array cmd[]
    char *cmd[20];
    int i = 0;

    cmd[i] = strtok(input_str," \t\n");
    while(cmd[i] != NULL)
    {
        i++;
        cmd[i] = strtok(NULL," \t\n");
    }
    i++;
    cmd[i] = NULL;
    
    // Step 2: Locate '|' tokens and record start index of each command stage
    int pipe_count = 0;
    i=0;
    int cmd_pos[20];
    cmd_pos[0] = 0;

    while(cmd[i] != NULL)
    {
        if(strcmp(cmd[i], "|") == 0)
        {
            cmd[i] = NULL;   
            pipe_count++;
            cmd_pos[pipe_count] = i+1;
        }
        i++;
    }

    int cmd_count = pipe_count + 1; //cmd_count is the number of commands—and there is always 1 more command than pipes.

    if(pipe_count == 0)
    {
        execvp(cmd[0],cmd);
        perror(RED "execvp" RESET);
        exit(1);
    }
    // Step 3: pipe -> fork a child, run execvp, and wait for completion
    //implementation n pipe logic  since pipe is present
    int prev_read_fd = -1;

    for(int j = 0;j < cmd_count;j++)
    {
        int fd[2];

        if (j != cmd_count - 1)
        {
            status = pipe(fd);
            if (status == -1)
            {
                perror(RED "pipe" RESET);
                return;
            }
        }

        int pid = fork();
        if (pid < 0)
        {
            perror(RED "fork" RESET);
            return;
        }

        switch(pid)
        {
            case -1 : 
                printf("Failure\n");
                return ;

            case 0 : 
                //child process
                if (prev_read_fd != -1)
                {
                    dup2(prev_read_fd, STDIN_FILENO);
                    close(prev_read_fd);
                }
                if(j != cmd_count - 1)
                {
                    close(fd[0]);
                    dup2(fd[1],STDOUT_FILENO);
                    close(fd[1]);
                }
                execvp(cmd[cmd_pos[j]] , cmd + cmd_pos[j]);
                perror(RED "execvp" RESET);
                exit(1);

            default :
                // parent process
                if(prev_read_fd != -1)
                {
                    close(prev_read_fd);
                }
                if(j != cmd_count - 1)
                {
                    close(fd[1]);
                    prev_read_fd = fd[0];
                }
                break;
        }
    }
      for(i = 0; i < cmd_count;i++)
    {
        wait(NULL);
    }
    return ;
}

