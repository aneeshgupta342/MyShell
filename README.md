🐚 MyShell – Custom Unix-like Shell in C

MyShell is a lightweight Unix-like command-line shell implemented in C.
It supports fundamental Linux commands, file and directory management, and also handles pipes, I/O redirection, and built-in commands like cd, pwd, ls, and more.
This project demonstrates process creation, system calls, and I/O handling in UNIX using the C language.

⚙️ Features

✅ Built-in Commands

pwd – Print current working directory

cd <dir> – Change directory

mkdir <dir> – Create a directory

rmdir <dir> – Remove a directory

ls [path] – List files in the directory

cp <src> <dest> – Copy files

exit – Exit the shell

✅ Advanced Shell Features

Piping (|): Chain multiple commands, e.g., ls | grep txt

Redirection:

">" for output redirection

"<" for input redirection

">>" for output append

Executes any external Linux command using execvp()

🧠 System Concepts Used

System Calls: fork(), execvp(), wait(), dup2(), pipe(), open(), close()

Directory Operations: opendir(), readdir(), getcwd(), chdir()

File Operations: read(), write(), mkdir(), rmdir()

Process Management: Parent-child communication via pipes and file descriptors

🏗️ Compilation and Execution
1️⃣ Compile
gcc MyShell.c -o MyShell

2️⃣ Run
./MyShell

23CS01004_MyShell:/home/user>> pwd
/home/user

23CS01004_MyShell:/home/user>> mkdir test

23CS01004_MyShell:/home/user>> cd test

23CS01004_MyShell:/home/user/test>> ls

23CS01004_MyShell:/home/user/test>> exit
