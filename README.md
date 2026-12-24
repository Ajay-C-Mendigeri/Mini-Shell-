# Mini-Shell-# Mini Shell in C

A simple Linux command-line shell developed in C, inspired by the basic functionality of the Bash shell. This project demonstrates how a shell works internally through command parsing, process creation, command execution, pipelines, signal handling, and basic job control.

## Project Brief

The **Mini Shell** is a command-line interpreter that accepts user commands and executes them using Linux system calls.

It supports built-in commands, external commands, pipelines, signal handling, and basic foreground and background job management.

The project is designed to understand the fundamental working principles of a Unix/Linux shell.

## Features

- **Custom Prompt:** Supports changing the shell prompt using `PS1=`.
- **Built-in Commands:** Supports `cd`, `pwd`, `echo`, `exit`, `jobs`, `fg`, and `bg`.
- **External Commands:** Executes Linux commands using `fork()` and `execvp()`.
- **Pipeline Support:** Connects multiple commands using pipes (`|`).
- **Signal Handling:** Handles signals such as `SIGINT`, `SIGTSTP`, and `SIGCHLD`.
- **Job Control:** Provides basic job management using `jobs`, `fg`, and `bg`.
- **Process Management:** Uses process creation, process groups, and foreground terminal control.

## Technologies Used

- **Programming Language:** C
- **Operating System:** Linux
- **Compiler:** GCC
- **System Calls:** `fork()`, `execvp()`, `waitpid()`, `pipe()`, `dup2()`
- **Signal Handling:** `signal()`, `SIGINT`, `SIGTSTP`, `SIGCHLD`
- **Process Management:** `setpgid()`, `tcsetpgrp()`
- **Data Structures:** Singly Linked List
- **Version Control:** Git and GitHub



## Compilation

Compile the project using GCC:

```bash
gcc main.c -o minishell
```

## Execution

Run the shell:

```bash
./minishell
```

## Supported Commands

### Built-in Commands

```bash
pwd
cd /home
echo Hello World
jobs
fg 
bg 
exit
```

### External Commands

```bash
ls
ls -l
date
whoami
uname -a
```

### Pipeline Commands

```bash
ls | wc -l
ps aux | grep bash
```

### Custom Prompt

```bash
PS1=ajay$
```

## Key System Calls and Their Purpose

| System Call | Purpose |
|---|---|
| `fork()` | Creates a child process |
| `execvp()` | Executes an external command |
| `waitpid()` | Waits for child process state changes |
| `pipe()` | Creates a communication channel between processes |
| `dup2()` | Redirects standard input and output |
| `setpgid()` | Places processes into process groups |
| `tcsetpgrp()` | Sets the foreground process group of the terminal |

## Key Challenges and Learnings

- Understanding the internal working of the Bash shell.
- Creating and managing child processes using `fork()` and `execvp()`.
- Implementing pipelines using `pipe()` and `dup2()`.
- Handling terminal signals such as `Ctrl+C` and `Ctrl+Z`.
- Managing foreground and background jobs.
- Understanding process groups and terminal control.
- Implementing job tracking using a singly linked list.

## Learning Outcomes

Through this project, I gained practical knowledge of:

- Linux process management.
- System programming in C.
- Inter-process communication using pipes.
- Signal handling.
- File descriptor management.
- Process groups and job control.
- How a basic Unix/Linux shell works internally.

## Limitations

This is a basic Bash-like shell developed for learning purposes. It does not implement all Bash features, such as advanced command substitution, shell scripting, input/output redirection, globbing, and full job-control behavior.



