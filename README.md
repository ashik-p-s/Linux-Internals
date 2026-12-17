# Linux-Internals

Linux systems programming projects implemented in C, starting with a custom command-line shell (`minishell`).

## `Minishell`
- **Prompt & Input Parsing:** Custom `PS1` prompt support and command/argument parsing.
- **Command Execution:** Built-in commands alongside external command execution.
- **IPC & Process Control:** Multi-stage piping, signal handling, and background/foreground job control.

## Build & Run
```bash
make
./minishell
