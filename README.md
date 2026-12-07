# Console Text Editor in C

A command-line text editor written in C. Lines are stored in a **doubly linked list**, and multi-level **undo/redo** is built on **dynamic array stacks**. It supports insert/delete at the cursor, cursor navigation, find/replace, copy/cut/paste and `.txt` file handling.

Built as a data-structures project: linked lists, stacks, dynamic memory management and a modular multi-file C layout.

## Features

- Insert text at the cursor, add new lines, delete characters or whole lines
- Multi-level undo / redo (a `replace` across many lines undoes in one step)
- Cursor navigation: up, down, left, right, start/end of line, start/end of file
- Find and replace with line and column reporting
- Copy, cut and paste (cut and paste are undoable)
- Open, save and close `.txt` files (lines of any length)
- Cursor position tracking
- Interactive command prompt with a built-in `help` menu
- Clean memory handling: checked clean with AddressSanitizer and LeakSanitizer

## Build and run

Requires GCC and a Linux/Unix environment (it uses POSIX `getline`).

```bash
make
./text_editor              # start with an empty buffer
./text_editor notes.txt    # open a file at startup
make clean                 # remove build files
```

## Commands

| Group | Command | What it does |
|---|---|---|
| Editing | `insert <text>` | Insert text at the cursor |
| | `insert` | Then type the next line to add it as a new line |
| | `delete <n>` | Delete n characters before the cursor |
| | `deleteLine` | Delete the cursor line |
| | `copy <n>` / `cut <n>` | Copy or cut n characters before the cursor |
| | `paste` | Paste the clipboard at the cursor |
| | `undo` / `redo` | Undo or redo the last edit |
| Cursor | `moveCursorUp` / `Down` / `Left` / `Right` | Move the cursor |
| | `jumpToStartOfLine` / `jumpToEndOfLine` | Jump within the line |
| | `jumpToStartOfFile` / `jumpToEndOfFile` | Jump within the file |
| | `showCursorPosition` | Show the cursor line and column |
| Search | `find <text>` | List every match with line and column |
| | `replace <old> <new>` | Replace every occurrence of a word |
| Files | `open <file.txt>` | Load a file |
| | `save <file.txt>` | Save the buffer |
| | `close` | Close the file and clear the editor |
| Display | `print` | Show the text and cursor position |
| | `displayText` | Show the text only |
| | `help` | Show the command menu |
| | `exit` | Quit |

## Sample session

```
Enter command: insert Hello World
✅ Text inserted successfully.

Enter command: insert
Programming is fun!
✅ Text inserted successfully.

Enter command: delete 5
✅ Deleted 5 characters successfully.

Enter command: print
Line 1: Hello World
Line 2: Programming is
Cursor position: Line 2, Column 14

Enter command: undo
✅ Undo operation successful.

Enter command: copy 5
✅ Copied 5 characters.

Enter command: paste
✅ Pasted successfully.

Enter command: find the
🔍 Found " the " at Line 1, Column 1
✅ Search completed. 1 matches found.
```

## How it works

**Text storage.** Each line is a node in a doubly linked list. The editor struct keeps pointers to the head, tail and current line, plus the cursor line and column.

```c
typedef struct TextEditor
{
    Node* head;        // first line
    Node* tail;        // last line
    Node* cursor;      // current line
    int   cursorLine;  // line number of the cursor
    int   cursorPos;   // column of the cursor
} TextEditor;
```

**Undo / redo.** Two stacks (undo and redo) are dynamic arrays that start at 16 entries and double when full. Every edit pushes an `Edit_action` that records the edit type (`INSERT_TEXT`, `DELETE_TEXT`, `INSERT_LINE`, `DELETE_LINE`, `REPLACE_LINE`), the position, the affected text and the previous cursor. Undo pops from one stack and pushes onto the other. A new edit clears the redo stack. A multi-line `replace` stores one action per changed line, and all of them undo together.

**Clipboard.** `cut` copies the text and then calls the normal delete, and `paste` calls the normal insert. Both therefore reuse the undo/redo path with no special cases.

## Project structure

```
.
├── Makefile
├── text_editor.c / .h     # main loop and shared types
├── function.c             # init and command dispatch (handle_command)
├── text_ops.c             # insert, delete, undo, redo, menu, print
├── cursor_navigation.c    # cursor movement and jumps
├── file_ops.c             # open, save, close
├── display_search.c       # display, cursor position, find, replace
├── clipboard.c            # copy, cut, paste
└── redo_undo.c / .h       # Edit_action and the dynamic array stack
```

## Limitations

- Only `.txt` files can be opened or saved.
- `delete`, `copy` and `cut` act on the current line, before the cursor.
- `replace` takes two single words (no spaces in either).
- One file is edited at a time.

## What I learned

- Designing a doubly linked list for line storage
- Building an undo/redo system on dynamic array stacks, including batched actions
- Managing ownership of heap memory across modules (stack-owned strings, a clipboard that survives file changes)
- Testing C code with AddressSanitizer and UBSan
- Splitting a program into modules with a shared header and a Makefile
