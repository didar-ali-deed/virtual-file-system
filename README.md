# Virtual File System Emulator

A small **in-memory file system emulator written in C**. It provides a command-line interface for exploring common Unix-like file and directory operations, managing basic permissions, and saving or restoring the emulated file-system state.

This is an educational emulator. It does not mount a real disk, modify the host operating system's file system, or implement the complete POSIX file-system specification.

## Features

### Directory and navigation operations

- `mkdir` — create a directory.
- `cd` — change the current emulated directory.
- `pwd` — print the current emulated path.
- `ls` — list directory contents.

### File operations

- `touch` — create a file.
- `rm` — remove a file.
- `cp` — copy a file.
- `mv` — move or rename an entry.

### Permissions and ownership

- `chmod` — change emulated permissions.
- `chown` — change emulated ownership.

### Additional operations

- `rmdir` — remove a directory.
- `ln` — create a symbolic link.
- `find` — search for entries.
- `df` and `du` — inspect emulated storage usage.
- `save` and `load` — persist and restore the emulated state.

## Requirements

- A C compiler such as GCC.
- GNU Make.
- A compatible POSIX-like build environment.

## Build and run

Clone the repository and build from its root directory:

```bash
git clone https://github.com/didar-ali-deed/virtual-file-system.git
cd virtual-file-system
make
./vfs
```

## Example session

Once the program is running, enter commands at the emulator prompt:

```text
mkdir projects
cd projects
touch notes.txt
ls
pwd
cd ..
save filesystem_state.txt
```

To restore a saved state in a later session, start the program and use:

```text
load filesystem_state.txt
```

The exact persistence format is handled by the application; use the same application version when restoring saved state unless compatibility has been verified.

## Project layout

```text
.
├── src/
│   ├── main.c       # Command-line interface and program entry point
│   └── vfs.c        # File-system operations
├── include/
│   └── vfs.h        # Shared declarations
├── Makefile
└── README.md
```

## How it works

The application maintains a virtual directory/file hierarchy in memory and applies commands to that data structure. The `save` and `load` commands serialize and restore the emulated state using a file supplied by the user.

Because the file system is emulated, its permissions, ownership, links, and storage accounting are application-level concepts; they do not change the permissions or ownership of real host files.

## Limitations

- The implementation is a learning project, not a production file system.
- It does not provide kernel-level mounting or interoperability with operating-system file tools.
- Behavior may differ from real Unix commands and POSIX semantics.
- Data remains in memory between commands and is retained across program runs only when explicitly saved.

## Clean build artifacts

If the Makefile provides the standard clean target, remove generated build outputs with:

```bash
make clean
```
