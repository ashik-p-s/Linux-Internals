#include<stdio.h>
#include "shell.h"

/*To store the modifiable prompt*/
char prompt[] = "minishell";
Slist *head = NULL;
int ext_cmd_count = 0;

int main()
{
    system("clear");
    scan_input(prompt, input_str);
    return 0;
}