#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <signal.h>
#include <termios.h>
#define BUILTIN 1
#define EXTERNAL 2
#define NO_COMMAND 3

char *external[153] = {"bash", "bunzip2", "busybox", "bzcat", "bzcmp", "bzdiff",
    "bzegrep", "bzexe", "bzfgrep", "bzgrep", "bzip2", "bzip2recover","bzless", "bzmore",
     "cat", "chacl", "chgrp", "chmod","chown", "chvt", "cp", "cpio", "dash", "date",
    "dbus-cleanup-sockets", "dbus-daemon", "dbus-uuidgen", "dd", "df", "dir","znew",
    "dmesg", "dnsdomainname", "domainname", "dumpkeys", "echo", "ed","egrep", "false",
    "fgconsole", "fgrep", "findmnt", "fuser","fusermount", "getfacl", "grep", "gunzip",
    "gzexe", "gzip","hostname", "ip", "kbd_mode", "kill", "kmod", "less","lessecho", 
    "lessfile", "lesskey", "lesspipe", "ln", "loadkeys","login", "loginctl", "lowntfs-3g",
    "ls", "lsblk", "lsmod","mkdir", "mknod", "mktemp", "more", "mount", "mountpoint","zmore",
    "mt", "mt-gnu", "mv", "nano", "nc", "nc.openbsd","netcat", "netstat", "nisdomainname",
    "ntfs-3g", "ntfs-3g.probe", "ntfs-3g.secaudit","ntfs-3g.usermap", "ntfscat", "ntfsck", 
    "ntfscluster", "ntfscmp", "ntfsdump_logfile","ntfsfix", "ntfsinfo", "ntfsls", "ntfsmftalloc",
    "ntfsmove", "ntfstruncate","ntfswipe", "open", "openvt", "pidof", "ping", "ping6","plymouth", 
    "plymouth-upstart-bridge", "ps", "pwd", "rbash", "readlink","red", "rm", "rmdir", "rnano", 
    "running-in-container", "run-parts","sed", "setfacl", "setfont", "setupcon", "sh", "sh.distrib",
    "sleep", "ss", "static-sh", "stty", "su", "sync","tailf", "tar", "tempfile", "touch", "true", "udevadm",
    "ulockmgr_server", "umount", "uname", "uncompress", "unicode_start", "vdir","vmmouse_detect", "which", 
    "whiptail", "ypdomainname", "zcat", "zcmp","zdiff", "zegrep", "zfgrep", "zforce", "zgrep", "zless",NULL};
    
struct Job{
    int job_id;
    pid_t pgid;
    char command[256];
    int status;
    struct Job *link;
};

// Global variables
int count=0;
int status=0;
int last_status=0;
struct Job *head = NULL;
int job_count = 0;
pid_t shell_pgid;
pid_t child_pid = 0;
int current_job_id = 0;
int previous_job_id = 0;

void insert_at_first(pid_t pgid, char *command);
void delete_job(int job_id);
void print_jobs(void);
void update_current_jobs(void);
struct Job *search_job(int job_id);

//built commands
char *builtins[] = {"echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
                    "set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
					"exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help","jobs","fg","bg", NULL};


//check cmd type
int cmd_type(char * cmd){
    int i;
    for(i = 0; builtins[i] != NULL; i++){
        if(strcmp(cmd, builtins[i]) == 0){
            return BUILTIN;
        }
    }
    for(i = 0; external[i] != NULL; i++){
        if(strcmp(cmd, external[i]) == 0){
            return EXTERNAL;
        }
    }
    return NO_COMMAND;
}

// Convert input string into argument array
void convert_to_2d_array(char *input, char *args[]){
    int i = 0;

    char *token = strtok(input, " \t");

    while (token != NULL && i < 49){
        args[i] = token;
        i++;

        token = strtok(NULL, " \t");
    }
    args[i] = NULL;
}

//inbuilt commands check
int execut_built_in_cmd(char *args[]){
    if(strcmp(args[0], "exit") == 0){
        exit(0);
    }
    else if(strcmp(args[0], "pwd") == 0){
        char path[1024];

        if(getcwd(path, sizeof(path)) != NULL)
            printf("%s\n", path);
        else
            perror("getcwd");
    }
    else if(strcmp(args[0], "cd") == 0){
        if(args[1] == NULL){
            args[1] = getenv("HOME");
        }

        if(args[1] != NULL){
            if (chdir(args[1]) == -1)
            perror("cd");
        }
        else{
            printf("cd: HOME not set\n");
        }
    }
    else if(strcmp(args[0], "echo") == 0){
        for(int i = 1; args[i] != NULL; i++){
            if(strcmp(args[i], "$$") == 0){
                printf("%d", getpid());
            }
            else if(strcmp(args[i], "$?") == 0){
                printf("%d", last_status);
            }
            else if(strcmp(args[i], "$SHELL") == 0){
                char *shell = getenv("SHELL");

                if(shell != NULL)
                    printf("%s", shell);
            }
            else{
                printf("%s", args[i]);
            }

            if(args[i + 1] != NULL)
                printf(" ");
        }
    }
     // Display jobs
    else if(strcmp(args[0],"jobs")==0){
        if (head == NULL)
            printf("No jobs\n");
        else
            print_jobs();
    }
    // Bring job to foreground
   else if (strcmp(args[0], "fg") == 0){
        int job_id;

        if (args[1] == NULL){
            job_id = current_job_id;
        }
        else{
            job_id = atoi(args[1] + (args[1][0] == '%' ? 1 : 0));
        }

        if (job_id == 0){
            printf("fg: current: no such job\n");
            return 1; 
        }

        struct Job *job = search_job(job_id);

        if (job == NULL){
            printf("fg: %%%d: no such job\n", job_id);
            return 1;
        }

        pid_t pgid = job->pgid;

        printf("%s\n", job->command);

        tcsetpgrp(STDIN_FILENO, pgid);

        kill(-pgid, SIGCONT);

        int child_status;

        waitpid(-pgid, &child_status, WUNTRACED);

        tcsetpgrp(STDIN_FILENO, shell_pgid);

        if (WIFSTOPPED(child_status)){
            job->status = 1;
        }
        else{
            delete_job(job_id);
        }
        update_current_jobs();
    }
    else if (strcmp(args[0], "bg") == 0){
        int job_id;

        if (args[1] == NULL){
            job_id = current_job_id;
        }
        else{
            job_id = atoi(args[1] + (args[1][0] == '%' ? 1 : 0));
        }

        if (job_id == 0){
            printf("bg: current: no such job\n");
            return 1;
        }

        struct Job *job = search_job(job_id);

        if (job == NULL){
            printf("bg: %%%d: no such job\n", job_id);
            return 1;
        }

        if (job->status == 0){
            printf("bg: job %d already in background\n", job_id);
            return 1;
        }

        kill(-job->pgid, SIGCONT);

        job->status = 0;

        printf("[%d]+ %s &\n", job->job_id, job->command);
        update_current_jobs();
    }
    return 0;
}

//execute external commands
void execute_external(char *args[]){
    // if no pipe
    if (count == 0){
        pid_t pid = fork();

        if (pid == 0){
            // Child process
            setpgid(0, 0);

            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            signal(SIGQUIT, SIG_DFL);
            signal(SIGTTIN, SIG_DFL);
            signal(SIGTTOU, SIG_DFL);

            execvp(args[0], args);

            perror("execvp");
            _exit(127);
        }
        else if (pid > 0){
            // Parent process
            setpgid(pid, pid);

            // Give terminal control to child
            tcsetpgrp(STDIN_FILENO, pid);

            int child_status;

            waitpid(pid, &child_status, WUNTRACED);

            // Return terminal control to shell
            tcsetpgrp(STDIN_FILENO, shell_pgid);

            if (WIFSTOPPED(child_status)){
                insert_at_first(pid, args[0]);

                printf("\n[%d] Stopped %s\n",job_count, args[0]);
            }
            else if (WIFEXITED(child_status)){
                last_status = WEXITSTATUS(child_status);
            }
            else if (WIFSIGNALED(child_status)){
                last_status = 128 + WTERMSIG(child_status);
            }
        }

    }
    // N pipes are present
    else{
        int cmd_count = count+1;

        char ***cmds = malloc(cmd_count*sizeof(char *));  //allocate command array
        pid_t *pids= malloc(cmd_count*sizeof(pid_t));   //allocate PID array

        //count arguments for each command
        int c = 0;
        int arg_count = 0;

        for(int i = 0; args[i] != NULL; i++){
            if(strcmp(args[i], "|") == 0){
                c++;
                arg_count = 0;
            }
            else{
                arg_count++;
            }
        }

        // Allocate memory for each command
        c = 0;
        int j = 0;

        for(int i = 0; i < cmd_count; i++){
            int n = 0;

            while(args[j] != NULL && strcmp(args[j], "|") != 0){
                n++;
                j++;
            }

            cmds[i] = malloc((n + 1) * sizeof(char *));

            if(cmds[i] == NULL){
                perror("malloc");

                for(int k = 0; k < i; k++)
                    free(cmds[k]);

                free(cmds);
                free(pids);
                return;
            }

            for(int k = 0; k < n; k++)
                cmds[i][k] = args[j - n + k];

            cmds[i][n] = NULL;

            if (args[j] != NULL)
                j++;
        }

        //Create pipes and execute commands
        int prev_fd = -1;
        int fd[2];

        for(int i = 0; i < cmd_count; i++){
            // Create pipe except for last command
            if (i < cmd_count - 1){
                if (pipe(fd) == -1){
                    perror("pipe");
                    break;
                }
            }

            pid_t pid = fork();

            if(pid == 0){
                // CHILD PROCESS
                // Connect previous pipe to stdin
                if(prev_fd != -1){
                    dup2(prev_fd, STDIN_FILENO);
                    close(prev_fd);
                }

                // Connect current pipe to stdout
                if(i < cmd_count - 1){
                    close(fd[0]);

                    dup2(fd[1], STDOUT_FILENO);
                    close(fd[1]);
                }

                execvp(cmds[i][0], cmds[i]);

                perror("execvp");
                exit(127);
            }
            else if(pid > 0){
                // PARENT PROCESS

                pids[i] = pid;

                if (prev_fd != -1)
                    close(prev_fd);

                if(i < cmd_count - 1){
                    close(fd[1]);
                    prev_fd = fd[0];
                }
            }
        }
         // Close remaining descriptor
        if (prev_fd != -1)
            close(prev_fd);

        // Step 4: Wait for child processes
        for (int i = 0; i < cmd_count; i++){
            if(pids[i] > 0)
                waitpid(pids[i], &status, 0);
        }

        // Step 5: Free allocated memory
        for(int i = 0; i < cmd_count; i++){
            free(cmds[i]);
        }
        free(cmds);
        free(pids);
    }
}
volatile sig_atomic_t sigint_received = 0;
volatile sig_atomic_t sigtstp_received = 0;
volatile sig_atomic_t sigchld_received = 0;


void insert_at_first(pid_t pgid, char *command){
    struct Job *new = malloc(sizeof(struct Job));

    new->job_id = ++job_count;
    new->pgid = pgid;

    strcpy(new->command, command);

    new->status = 1;  // Stopped

    new->link = head;
    head = new;
    update_current_jobs();
}

void delete_job(int job_id){
    struct Job *temp = head;
    struct Job *prev = NULL;

    if (head == NULL){
        printf("Job list is empty\n");
        return;
    }

    while (temp != NULL){
        if (temp->job_id == job_id){
            if (prev == NULL){
                head = temp->link;
            }
            else{
                prev->link = temp->link;
            }
            free(temp);

            printf("Job %d deleted\n", job_id);
            return;
        }

        prev = temp;
        temp = temp->link;
    }
    update_current_jobs();
    printf("Job not found\n");
}

void update_current_jobs(void){
    current_job_id = 0;
    previous_job_id = 0;

    struct Job *temp = head;

    if (temp != NULL){
        current_job_id = temp->job_id;
        temp = temp->link;
    }

    if (temp != NULL)
        previous_job_id = temp->job_id;
}

void print_jobs(void){
    struct Job *temp = head;

    while (temp != NULL){
        char marker = ' ';

        if (temp->job_id == current_job_id)
            marker = '+';
        else if (temp->job_id == previous_job_id)
            marker = '-';

        printf("[%d]%c  %s  %s\n",
               temp->job_id,
               marker,
               temp->status == 1 ? "Stopped" : "Running",
               temp->command);

        temp = temp->link;
    }
}
struct Job *search_job(int job_id){
    struct Job *temp = head;

    while (temp != NULL){
        if (temp->job_id == job_id)
            return temp;

        temp = temp->link;
    }
    return NULL;
}


void signal_handler(int signum){
    if(signum==SIGINT){
        if(child_pid==0){
            sigint_received=1;
            write(STDOUT_FILENO,"\n",1);
        }
    }
    else if(signum==SIGTSTP){
        if(child_pid==0){
            sigtstp_received=1;
            write(STDOUT_FILENO,"\n",1);
        }
    }
    else if(signum==SIGCHLD){
        sigchld_received=1;
    }
}

int main(int argc, char *argv[]){
    char user_name[50] = "mini_shell$";
    char input[50];
    char *args[50];
    int i;

    shell_pgid = getpid();

    setpgid(shell_pgid, shell_pgid);
    tcsetpgrp(STDIN_FILENO, shell_pgid);

    signal(SIGINT, SIG_IGN);
    signal(SIGTSTP, SIG_IGN);
    signal(SIGQUIT, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);

    system("clear");

    while(1){
        count=0;
        printf("%s:",user_name);
        fgets(input, sizeof(input), stdin);
        input[strcspn(input, "\n")] = '\0';   //remove newline
        if(strncmp(input,"PS1=",4) == 0){
            strcpy(user_name, input+4);
            continue;
        }

        // Count number of pipes
        for(i = 0; input[i]!='\0'; i++){
            if(input[i]== '|')
            count++;
        }

        convert_to_2d_array(input, args);
    
        int type = cmd_type(args[0]);
    
        switch (type){
                case BUILTIN:
                    printf("Builtin command\n");
                    execut_built_in_cmd(args);
                    break;
    
                case EXTERNAL:
                    printf("External command\n");
                    execute_external(args);
                    break;
    
                case NO_COMMAND:
                    printf("Command not found\n");
                    break;
        }
    }
    return 0;
}