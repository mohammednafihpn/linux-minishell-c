#include "shell.h"

int pid;        //declared globally because for reducing the printing the prompt  based on condition

int status;
 
char *external_cmd[155];

input_t *head = NULL;

void signal_handler(int signum)
{
    extern char prompt[];
    extern char input_str[];

    if(signum == SIGINT)
    {
        if(pid == 0)
        {
            printf("\n"ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET, prompt);
            fflush(stdout);
        }
        

    }
    else if(signum == SIGTSTP)
    {
        if(pid == 0)
        {
            printf("\n" ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET, prompt);
            fflush(stdout);
        }
        else
            //logic for inserting the stopped proc in SLL -> insert_first()
        {
            input_t *existing = find_by_pid(head, pid);
            if (existing != NULL)
            {
                // Job came from fg / fg <pid>; update state instead of duplicating
                strcpy(existing->state, "Stopped");
                printf("\n" ANSI_COLOR_YELLOW "[%d]  Stopped    %s" ANSI_COLOR_RESET "\n", pid, existing->cmd);
            }
            else
            {
                insert_first(&head, pid, input_str, "Stopped");
                printf("\n" ANSI_COLOR_YELLOW "[%d]  Stopped    %s" ANSI_COLOR_RESET "\n", pid, input_str);
            }
        }
    }
    else if(signum == SIGCHLD)
    {
        //Reap the terminated background child processes without blocking the shell
        int bg_status;
        int dead_pid;
        //how to clear the resources ?
        // Reap terminated background child processes without blocking the shell
        while ((dead_pid = waitpid(-1, &bg_status, WNOHANG)) > 0)
        {
            // Resources cleaned up for finished background child
            delete_by_pid(&head, dead_pid);

            if (WIFEXITED(bg_status))
            {
                printf("\n" ANSI_COLOR_CYAN "[%d]  Done (exit status: %d)" ANSI_COLOR_RESET "\n",dead_pid, WEXITSTATUS(bg_status));
            }
            else if (WIFSIGNALED(bg_status))
            {
                printf("\n" ANSI_COLOR_RED "[%d]  Terminated by signal %d" ANSI_COLOR_RESET "\n",dead_pid, WTERMSIG(bg_status));
            }

            if (pid == 0)
            {
                printf(ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET, prompt);
                fflush(stdout);
            }
        }
    }
}

void scan_input(char *prompt, char *input_str)
{
    //register signals
    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);
    
    extract_external_commands(external_cmd);

    while(1)
    {
        printf(ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET, prompt);
        fflush(stdout);
        if (scanf("%[^\n]", input_str) != 1)
        {
            clearerr(stdin);
            getchar();
            continue;
        }

        getchar();

        //check the input_str contains "PS1="  or not ->strncmp()

        //if it is
        if(strncmp(input_str, "PS1=", 4) == 0)
        {
            if(input_str[4] != ' ' && input_str[4] != '\t' && input_str[4] != '\0' && strchr(input_str + 4, ' ') == NULL)
            {
                strcpy(prompt, input_str+4);
            }
            else
            {
                //print error
                printf(ANSI_COLOR_RED "%s: Invalid Command" ANSI_COLOR_RESET "\n", input_str);
                continue;
            }
        }
        //else
        else
        {
            //check for trailing '&' for direct background exexcution (eg; sleep 50 &)
            int is_bg  = 0;
            int len = strlen(input_str);

            while(len > 0 && (input_str[len-1] == ' ' || input_str[len-1] == '\t'))
            {
                input_str[--len] = '\0'; //Trim trailing whitespace
            }
            if(len >0 && input_str[len-1] == '&')
            {
                is_bg = 1;
                input_str[--len] = '\0';    //Strip '&' before parsing command

                while(len > 0 && (input_str[len-1] == ' '|| input_str[len-1] == '\t'))
                {
                    input_str[--len] = '\0'; //Trim spaces before '&
                }
            }

            //get the command
            char *cmd = get_command(input_str);
            //check command type
            int ret = check_command_type(cmd);

            if(ret == BUILTIN)
            {
                // Check for output redirection '>' or '>>' on built-in commands (e.g., pwd >> file.txt, echo hi > file.txt)
                int saved_stdout = -1;
                char *redir = strstr(input_str, ">>");
                int is_append = 1;

                if (redir == NULL)
                {
                    redir = strchr(input_str, '>');
                    is_append = 0;
                }

                if (redir != NULL)
                {
                    // Extract filename after '>' or '>>'
                    char *filename = redir + (is_append ? 2 : 1);
                    while (*filename == ' ' || *filename == '\t')
                    {
                        filename++;
                    }
                    // Strip operator and filename from input_str before executing built-in
                    *redir = '\0';
                    int k = strlen(input_str);
                    while (k > 0 && (input_str[k - 1] == ' ' || input_str[k - 1] == '\t'))
                    {
                        input_str[--k] = '\0';
                    }

                    int flags = O_WRONLY | O_CREAT | (is_append ? O_APPEND : O_TRUNC);
                    int fd = open(filename, flags, 0644);
                    if (fd == -1)
                    {
                        perror("open");
                        continue;
                    }

                    saved_stdout = dup(STDOUT_FILENO);   // Save terminal stdout
                    dup2(fd, STDOUT_FILENO);             // Redirect stdout to file
                    close(fd);
                }

                //execute internal cmds
                execute_internal_commands(input_str);

                // Restore terminal stdout if it was redirected
                if (saved_stdout != -1)
                {
                    fflush(stdout);
                    dup2(saved_stdout, STDOUT_FILENO);
                    close(saved_stdout);
                }


            }
            else if(ret == EXTERNAL)
            {
                //logic for external cmds
                //in child process call exec otherwisse it will be overwerrittrn
                int child_pid = fork();

                if(child_pid >0)
                {

                    if (is_bg)
                    {
                        signal(SIGCHLD, signal_handler);
                        insert_first(&head, child_pid, input_str, "Running");
                        printf(ANSI_COLOR_CYAN "[%d] %s &" ANSI_COLOR_RESET "\n", child_pid, input_str);
                        pid = 0;
                    }
                    //parent
                    //waitpid
                    else
                    {
                        pid = child_pid;
                        waitpid(pid, &status, WUNTRACED);   //WUNTRACED - let know the parent even if child stopped
                        
                        if (WIFSIGNALED(status) && WTERMSIG(status) == SIGINT)
                        {
                            printf("\n");
                        }
                        pid = 0;       //rsetting the pid after child stops or finishes Otherwise, if the user presses Ctrl+C or Ctrl+Z later while sitting idle
                    }
                }
                else if(pid == 0)
                {
                    //child
                    //make deafult behaviour while executing with comments (register signal)
                    signal(SIGINT, SIG_DFL); //deafult behaviour for ctrl+c
                    signal(SIGTSTP, SIG_DFL);   //default behaviour for ctrl+z

                    //execute external commands
                    execute_external_commands(input_str);
                }
                else
                {
                    perror("fork");
                    pid = 0;
                }

            }
            else
            {
                //print error
                printf(ANSI_COLOR_RED "%s: command not found" ANSI_COLOR_RESET "\n", cmd);
            }
        }


    }

    



}