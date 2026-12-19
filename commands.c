#include "shell.h"
extern int pid;
extern int status;
/*builtin commands*/
char *builtins[] = {"echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
						"set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
						"exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help", "fg", "bg","jobs", NULL};



//storing the text contents into 2D array
void extract_external_commands(char **external_commands)
{
	//step 1=> open a file in read mode
	FILE *fp = fopen("external_cmd.txt", "r");
	if(fp == NULL)
	{
		perror("Failure");
		exit(1);
	}
	//step 2=> read the content till \n
	char buffer[50];
	int i =0;
	while(fgets(buffer, sizeof(buffer), fp) != NULL)
	{
		// Remove trailing '\n' (and '\r' if present)
		/*int len = strlen(buffer);
		if (len > 0 && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r'))
		{
			buffer[len - 1] = '\0';
			len--;
		}*/
		buffer[strcspn(buffer, "\r\n")] = '\0';

		// Skip empty lines if any
		if (buffer[0] == '\0')
		{
			continue;
		}

		//step 3=>take the lenght of the command
		int len = strlen(buffer);

		//step 4=>allocate a col memory based on lenght
		external_commands[i] = malloc(len + 1);
		if (external_commands[i] == NULL)
		{
			perror("malloc");
			fclose(fp);
			exit(EXIT_FAILURE);
		}

		//step 5=>store the command in external_cmd[][]
		strcpy(external_commands[i], buffer);
		i++;

	}

	external_commands[i] = NULL;
	fclose(fp);
}

//get command
char *get_command(char *input_string)
{
	//fetch only the first word -> ls -l => fetch ls and return addr

	static char cmd[50];
	int i = 0;
	int j =0;

	while(input_string[i] == ' ' || input_string[i] == '\t')
	{
		i++;
	}
	while(input_string[i] != ' ' && input_string[i] != '\t' && input_string[i] != '\0' && j < 49)
	{
		cmd[j++] = input_string[i];
		i++;
	}
	cmd[j] = '\0';
	return cmd;
}

//check command - external/internal
int check_command_type(char *command)
{
	extern char *external_cmd[];

	if(command == NULL ||command[0] == '\0')
	{
		return NO_COMMAND;
	}
	//compare command with buitins 2D arrays
	int i=0;
	while(builtins[i] != NULL)
	{
		//if it is matching
		if(strcmp(command, builtins[i]) == 0)
		{
			return BUILTIN;
		}
		i++;

	}
	//compare the cmd[] with external_cmd[][]
	i = 0;
	while(external_cmd[i] != NULL)
	{
		//if it is matching
		if(strcmp(command, external_cmd[i]) == 0)
		{
			return EXTERNAL;
		}
		i++;
	}

	//else

	return NO_COMMAND;
}

//insert
void insert_first(input_t **head, int pid, char *cmd, char *state)
{
	input_t *new = malloc(sizeof(input_t));
	if(new == NULL)
	{
		return;
	}
	new->pid = pid;
	strncpy(new->cmd, cmd, sizeof(new->cmd)-1);
	new->cmd[sizeof(new->cmd)-1] = '\0';
	strncpy(new->state, state, sizeof(new->state)-1);
	new->state[sizeof(new->state) - 1] = '\0';

	new->link = *head;
	*head = new;
}

//delete
void delete_first(input_t **head)
{
	if(*head == NULL)
	{
		return;
	}
	input_t *temp = *head;
	*head = (*head)->link;
	free(temp);
}

//delete a specific job node byb PID (used by SIGCHLD and fg <pid>)
void delete_by_pid(input_t **head, int target_pid)
{
	if(*head == NULL)
	{
		return;
	}
	input_t *temp = *head;
	input_t *prev = NULL;

	while(temp != NULL)
	{
		if(temp->pid == target_pid)
		{
			if(prev == NULL)
			{
				*head = temp->link;	// target is at head
			}
			else
			{
				prev->link = temp->link;	// bypass target node
			}
			free(temp);
			return;
		}

		prev = temp;
		temp = temp->link;
	}
}

//find a specific job node by PID (used by fg <pid>)
input_t *find_by_pid(input_t *head, int target_pid)
{
	input_t *temp = head;
	while(temp != NULL)
	{
		if(temp->pid == target_pid)
		{
			return temp;
		}
		temp = temp->link;
	}
	return NULL;
}


//print the job list
void print_list(input_t *head)
{
	if(head == NULL)
	{
		return;
	}
	input_t *temp = head;
	while(temp != NULL)
	{
		printf(ANSI_COLOR_YELLOW "[%d]\t%-10s %s" ANSI_COLOR_RESET "\n", temp->pid, temp->state, temp->cmd);
		temp = temp->link;
	}
}
//execute internal commands
void execute_internal_commands(char *input_string)
{

	/*
	1.cd
	2.pwd
	3.exit
	4.echo $$
	5.echo $?
	6. echo $SHELL
	7.jobs
	8.fg
	9.bg
	*/

	//check the input_str conatins cd or not(using strncmp)
	if(strncmp(input_string, "cd", 2) == 0 && (input_string[2] == ' ' || input_string[2] == '\0'))
	{
		//if it is
		//chdir- sys call to change directory

		if (input_string[2] == '\0')
		{
			char *home = getenv("HOME");
			if (home != NULL && chdir(home) == -1)
			{
				perror("cd");
			}
		}
		else if(chdir(input_string+3) == -1) // cd+space - (total 3)
		{
			perror("cd");
		}
	}
	//check the input_str contains pwd or not
	else if(strncmp(input_string, "pwd", 3) == 0)
	{
		//if it
		//get current workinh directiry(getcwd)
		char buff[50];
		if(getcwd(buff, 50) != NULL)
		{
			//print => buff;
			printf(ANSI_COLOR_BLUE "%s" ANSI_COLOR_RESET "\n", buff);
		}
		else
		{
			perror("pwd");
		}
	}
	//check the input_str contains exit or not
	else if(strcmp(input_string, "exit") == 0)
	{
		//if it is
		//till usr give exit should run
		exit(0);
	}
	//check the input_str conatins echo $$ or not
	else if(strcmp(input_string, "echo $$") == 0)
	{
		//it is
		printf(ANSI_COLOR_CYAN "%d" ANSI_COLOR_RESET "\n", getpid());
	}
	//check the input_str conatins echo $? or not
	else if(strcmp(input_string, "echo $?") == 0)
	{
		//if it is
		//using WEXITSTATUS
		if (WIFEXITED(status))
		{
			printf("%d\n", WEXITSTATUS(status));
		}
		else if (WIFSIGNALED(status))
		{
			printf("%d\n", 128 + WTERMSIG(status));
		}
		else
		{
			printf("%d\n", status);
		}
	}
	//check the input string contains echo $SHELL OR NOT
	else if(strcmp(input_string, "echo $SHELL") == 0)
	{
		printf(ANSI_COLOR_CYAN "%s" ANSI_COLOR_RESET "\n", getenv("SHELL"));
	}

	//check the input_str contains jobs or not
	//validation
	else if(strcmp(input_string, "jobs") == 0)
	{
		//check head conatins NULL or not
		//if Null print error
		if(head == NULL)
		{
			printf(ANSI_COLOR_RED "No jobs" ANSI_COLOR_RESET "\n");
		}
		//if its
		else
		{
			print_list(head);
		}
	}	
	// Support both 'fg' (most recent job) and 'fg <pid>' (specific job)
	else if(strncmp(input_string, "fg", 2) == 0 && (input_string[2] == ' ' || input_string[2] == '\0'))
	{
		if(head == NULL)
		{
			printf(ANSI_COLOR_RED "fg: no current job" ANSI_COLOR_RESET "\n");
		}
		//if it is
		else
		{
			input_t *target = NULL;
			if(input_string[2] == '\0')
			{
				target = head;	// Default: most recent stopped/running job
			}
			else
			{
				int target_pid = atoi(input_string + 3);
				target = find_by_pid(head, target_pid);
			}

			if(target == NULL)
			{
				printf(ANSI_COLOR_RED "fg: job not found" ANSI_COLOR_RESET "\n");
			}
			else
			{
				pid = target->pid;
				printf(ANSI_COLOR_CYAN "%s" ANSI_COLOR_RESET "\n", target->cmd);
				kill(target -> pid , SIGCONT);
				waitpid(target -> pid, &status, WUNTRACED);	//wait until the proces completion
				pid = 0;

				if (!WIFSTOPPED(status))
				{
					delete_by_pid(&head, target->pid);// Remove completed/terminated job
		
				}
				else
				{
					strcpy(target->state, "Stopped"); // Keep in list if stopped again via Ctrl+Z
				}
			}
		}

	}
	//check the input_str contains bg or not(using kill)
	else if(strcmp(input_string, "bg") == 0)
	{
		if(head == NULL)
		{
			printf(ANSI_COLOR_RED "bg: no current job" ANSI_COLOR_RESET "\n");
		}
		//if it is
		else
		{
			// Keep job in list as "Running" so 'jobs' displays it until SIGCHLD reaps it
			strcpy(head->state, "Running");
			printf(ANSI_COLOR_CYAN "[%d] %s &" ANSI_COLOR_RESET "\n", head->pid, head->cmd);
			kill(head->pid, SIGCONT);
			signal(SIGCHLD, signal_handler);
		}
	}
	
}

//execute to external commands
void execute_external_commands(char *input_string)
{
	//convert the input_str[] to 2D arr -> cmd[][]
	char *cmd[50];
	int i =0;

	char *token = strtok(input_string, " ");
	while(token != NULL)
	{
		cmd[i++] = token;
		token = strtok(NULL, " ");
	}
	cmd[i] = NULL;
	//execvp doesnot get the expected ouput when there is pipe
	
	//check for ouput redirection '>' (overwrite) or '>>' (append)
	for(int j =0;j<i;j++)
	{
		if(strcmp(cmd[j], ">") == 0 || strcmp(cmd[j], ">>") == 0)
		{
			if (cmd[j + 1] == NULL)
			{
				fprintf(stderr, "syntax error: missing file operand\n");
				exit(1);
			}

			int flags = O_WRONLY | O_CREAT | (strcmp(cmd[j], ">>") == 0 ? O_APPEND : O_TRUNC);
			int fd = open(cmd[j + 1], flags, 0644);
			if (fd == -1)
			{
				perror("open");
				exit(1);
			}

			dup2(fd, STDOUT_FILENO); // Redirect stdout (fd 1) to target file
			close(fd);

			cmd[j] = NULL; // End argv before '>' / '>>' so execvp ignores them
			i = j;
			break;
		}
	}


	//check the pipe is present or not
	int pipe_count = 0;
	int cmd_pos[20];
	cmd_pos[0] = 0;
	for(int j=0;j<i;j++)
	{
		if(strcmp(cmd[j], "|") == 0)
		{
			cmd[j] = NULL;
			pipe_count++;
			cmd_pos[pipe_count] = j+1;
		}
	}
	//pipe is not present
	if(pipe_count == 0)
	{
		execvp(cmd[0], cmd);
		perror("execvp");
		exit(1);
	}
	//if pipe is present
	//use npipe logic
	else if(pipe_count > 0)
	{
		for(int j = 0;j <= pipe_count;j++)
		{
			int fd[2];
			if(j < pipe_count)
			{
				if(pipe(fd) == -1)
				{
					perror("pipe");
					exit(1);
				}
			}
			int pid = fork();
			if(pid == -1)
			{
				perror("fork");
				if(j < pipe_count)
				{
					close(fd[0]);
					close(fd[1]);
				}
				exit(1);
			}
			else if(pid == 0)
			{
				if(j < pipe_count)
				{
					close(fd[0]);
					dup2(fd[1], 1);
					close(fd[1]);
				}
				execvp(cmd[cmd_pos[j]], &cmd[cmd_pos[j]]);
				perror("execvp");
				exit(1);
			}
			else
			{
				// Parent connects read-end of current pipe to its stdin for the next child
				if (j < pipe_count)
				{
					dup2(fd[0], 0);
					close(fd[0]);
					close(fd[1]);
				}
			}
		}

		// Reap all pipeline children before exiting the wrapper child
		while (wait(NULL) > 0);
		exit(0);

	}

}