#include "shell.h"

#include <stdio.h>
char prompt[] = "minishell$: ";

char input_str[25];     //to store the input after the prompt

int main()
{
    char shell_path[256] = {0};
    if (readlink("/proc/self/exe", shell_path, sizeof(shell_path) - 1) != -1)
    {
        setenv("SHELL", shell_path, 1);
    }


    system("clear");
    
    scan_input(prompt, input_str);
    
    printf("minishell$: ");
}