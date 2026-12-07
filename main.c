#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "text_editor.h"


#include "redo_undo.h"

/*
#define MAX_CMD_LEN 1024

void initEditor(TextEditor* editor, DynamicArrayStack* undoStack, DynamicArrayStack* redoStack)
{
    editor->head       = NULL;
    editor->tail       = NULL;
    editor->cursor     = NULL;
    editor->cursorLine = 1;
    editor->cursorPos  = 0;

    initStack(undoStack, 16);
    initStack(redoStack, 16);
}

void printMenu(void)
{
    printf("\n===========================================================\n");
    printf("                    TEXT EDITOR v1.0\n");
    printf("===========================================================\n");
    printf("Commands:\n");
    printf("  insert <text>          Insert text at cursor\n");
    printf("  delete <num_chars>     Delete characters from cursor\n");
    printf("  up | down | left | right Move cursor\n");
    printf("  undo | redo            Undo or redo last edit\n");
    printf("  open <filename>        Open a file into editor\n");
    printf("  save <filename>        Save buffer to file\n");
    printf("  close                  Close current buffer\n");
    printf("  find \"<pattern>\"       Search for text\n");
    printf("  replace \"<old>\" \"<new>\" Replace text pattern\n");
    printf("  print                  Display text and cursor position\n");
    printf("  help                   Show this menu\n");
    printf("  exit                   Quit and free memory\n");
    printf("===========================================================\n");
}

// Helper to append a new line node to the doubly linked list
static void appendNode(TextEditor* editor, const char* lineText)
{
    Node* newNode = (Node*)malloc(sizeof(Node));
    if (!newNode)
    {
        fprintf(stderr, "❌ Error: Memory allocation failed for line node.\n");
        return;
    }

    newNode->data = (char*)malloc(strlen(lineText) + 1);
    if (!newNode->data)
    {
        free(newNode);
        fprintf(stderr, "❌ Error: Memory allocation failed for line content.\n");
        return;
    }
    strcpy(newNode->data, lineText);

    newNode->next = NULL;
    newNode->prev = editor->tail;

    if (editor->tail != NULL)
    {
        editor->tail->next = newNode;
    }
    else
    {
        editor->head = newNode;  // First node in the list
    }
    editor->tail = newNode;
}

void insert_text(TextEditor* editor, char* line, DynamicArrayStack* undo_stack,
                 DynamicArrayStack* redo_stack)
{
    Node* new = (Node*)malloc(sizeof(Node));
    if (new == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Memory allocation fail for line node\n");
        return;
    }

    new->data = (char*)malloc(strlen(line) + 1);
    if (new->data == NULL)
    {
        free(new);
        fflush(stdout);
        fprintf(stderr, "Error: memory allocation failed for line content\n");
        return;
    }

    strcpy(new->data, line);
    new->next = NULL;
    new->prev = editor->tail;

    // For not empty, add at last
    if (editor->tail != NULL)
    {
        editor->tail->next = new;
    }
    // For empty
    else
    {
        editor->head = new;
    }
    editor->tail = new;

    // 1. Create action record and push onto undo_stack
    UndoAction act;
    act.type           = ACT_APPEND_LINE;
    act.prevCursorLine = editor->cursorLine;
    act.prevCursorCol  = editor->cursorPos;
    act.text           = (char*)malloc(strlen(line) + 1);
    if (act.text != NULL)
    {
        strcpy(act.text, line);
    }
    pushStack(undo_stack, act);  // Uses your dynamic array stack push helper

    // 2. New edit invalidates previous redo history
    clearStack(redo_stack);
}


void undo_last(TextEditor* editor, DynamicArrayStack* undo_stack, DynamicArrayStack* redo_stack)
{
    if (isStackEmpty(undo_stack))
    {
        printf("Nothing to undo\n");
        return;
    }

    UndoAction act = popStack(undo_stack);

    if (act.type == ACT_APPEND_LINE)
    {
        Node* last = editor->tail;
        if (last != NULL)
        {
            if (last->prev != NULL)
            {
                // More than one node in the list
                editor->tail       = last->prev;
                editor->tail->next = NULL;
            }
            else
            {
                // Only one node was in the list
                editor->head = NULL;
                editor->tail = NULL;
            }

            // If cursor was pointing to the node being removed, move it safely
            if (editor->cursor == last)
            {
                editor->cursor = editor->tail;
            }

            free(last->data);
            free(last);
        }
    }

    // Restore cursor coordinates if tracked
    editor->cursorLine = act.prevCursorLine;
    editor->cursorPos  = act.prevCursorCol;

    // Push onto redo_stack so redo can re-append `act.text` later
    pushStack(redo_stack, act);
}


void openFile(TextEditor* editor, const char* filename)
{
    FILE* fp = fopen(filename, "r");
    if (!fp)
    {
        printf("❌ Error: File '%s' not found.\n", filename);
        return;
    }

    // Clear existing buffer before loading new content
    freeList(editor->head);
    editor->head       = NULL;
    editor->tail       = NULL;
    editor->cursor     = NULL;
    editor->cursorLine = 1;
    editor->cursorPos  = 0;

    char buf[1024];
    int  status;

    while (1)
    {
        buf[0] = '\0';

        // Read up to 1023 characters until '\n' (does NOT consume '\n')
        status = fscanf(fp, "%1023[^\n]", buf);

        if (status == EOF)
        {
            break;  // Reached end of file
        }

        // Check the next character in the stream to detect newline
        int ch = fgetc(fp);
        if (ch == '\n' || ch == EOF)
        {
            // Newline detected (or EOF at end of line): store line in DLL
            size_t len = strlen(buf);
            if (len > 0 && buf[len - 1] == '\r')
            {
                buf[--len] = '\0';  // Handle Windows CRLF (\r\n) if present
            }
            appendNode(editor, buf);

            if (ch == EOF)
            {
                break;
            }
        }
    }

    // Position cursor at the start of the loaded file
    editor->cursor     = editor->head;
    editor->cursorLine = 1;
    editor->cursorPos  = 0;

    fclose(fp);
    printf("✅ File '%s' opened successfully.\n", filename);
}


static void trimNewline(char* str)
{
    if (!str) return;
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r'))
    {
        str[--len] = '\0';
    }
}

int handleCommand(char* input, TextEditor* editor, DynamicArrayStack* undoStack,
                  DynamicArrayStack* redoStack)
{
    trimNewline(input);

    // Skip empty input lines
    if (input[0] == '\0')
    {
        return 1;
    }

    if (strcmp(input, "help") == 0)
    {
        printMenu();
    }
    else if (strcmp(input, "print") == 0)
    {
        displayText(editor);
    }
    else if (strncmp(input, "insert ", 7) == 0)
    {
        insertText(editor, input + 7, undoStack, redoStack);
    }
    else if (strncmp(input, "delete ", 7) == 0)
    {
        int count = 0;
        if (sscanf(input + 7, "%d", &count) == 1 && count > 0)
        {
            deleteCharacters(editor, count, undoStack, redoStack);
        }
        else
        {
            printf("❌ Error: Please specify a positive number of characters to delete.\n");
        }
    }
    else if (strcmp(input, "undo") == 0)
    {
        undoOperation(editor, undoStack, redoStack);
    }
    else if (strcmp(input, "redo") == 0)
    {
        redoOperation(editor, undoStack, redoStack);
    }
    else if (strcmp(input, "up") == 0)
    {
        moveCursorUp(editor);
    }
    else if (strcmp(input, "down") == 0)
    {
        moveCursorDown(editor);
    }
    else if (strcmp(input, "left") == 0)
    {
        moveCursorLeft(editor);
    }
    else if (strcmp(input, "right") == 0)
    {
        moveCursorRight(editor);
    }
    else if (strncmp(input, "open ", 5) == 0)
    {
        openFile(editor, input + 5);
    }
    else if (strncmp(input, "save ", 5) == 0)
    {
        saveFile(editor, input + 5);
    }
    else if (strcmp(input, "close") == 0)
    {
        closeFile(editor);
    }
    else if (strncmp(input, "find ", 5) == 0)
    {
        findText(editor, input + 5);
    }
    else if (strncmp(input, "replace ", 8) == 0)
    {
        replaceText(editor, input + 8, undoStack, redoStack);
    }
    else if (strcmp(input, "exit") == 0)
    {
        return 0;  // Signal main loop to exit
    }
    else
    {
        printf("❌ Error: Unknown command '%s'.\nType 'help' for available commands.\n", input);
    }

    return 1;
}

int main(int argc, char* argv[])
{
    TextEditor        editor;
    DynamicArrayStack undo_stack;
    DynamicArrayStack redo_stack;
    char              commandBuffer[MAX_CMD_LEN];

    initEditor(&editor, &undo_stack, &redo_stack);

    // Optional: load file if passed on command line (./text_editor notes.txt)
    if (argc > 1)
    {
        openFile(&editor, argv[1]);
    }

    printMenu();

    while (1)
    {
        printf("\nEnter command: ");
        fflush(stdout);

        if (fgets(commandBuffer, sizeof(commandBuffer), stdin) == NULL)
        {
            // Handle EOF (e.g., Ctrl+D) gracefully
            printf("\n");
            break;
        }

        if (!handleCommand(commandBuffer, &editor, &undoStack, &redoStack))
        {
            break;
        }
    }

    // Clean up all dynamically allocated memory before exiting
    freeList(editor.head);
    freeStack(&undoStack);
    freeStack(&redoStack);

    printf("👋 Goodbye! Thank you for using Text Editor v1.0\n");
    return 0;
}



//redo_undo.c

// duplicate a string on the heap, returns NULL on failure
static char* copy_string(const char* src)
{
    char* dest = malloc(strlen(src) + 1);
    if (dest) strcpy(dest, src);
    return dest;
}

// double the stack capacity when it is full
static int stack_grow(DynamicArrayStack* stack)
{
    // still has space, nothing to do
    if (stack->size < stack->capacity) return SUCCESS;

    int new_capacity = stack->capacity ? stack->capacity * 2 : 16;

    // use a temp pointer so the old array is not lost if realloc fails
    Edit_action* temp = realloc(stack->actions, (size_t)new_capacity * sizeof(Edit_action));
    if (!temp) return FAILURE;

    stack->actions  = temp;
    stack->capacity = new_capacity;
    return SUCCESS;
}

// push an action whose text is already heap-owned (no copy made)
int stack_push_owned(DynamicArrayStack* stack, Edit_action action)
{
    if (stack_grow(stack) == FAILURE) return FAILURE;
    stack->actions[stack->size++] = action;
    return SUCCESS;
}

// push an action and keep its own copy of the text
int stack_push(DynamicArrayStack* stack, Edit_action action)
{
    action.text = copy_string(action.text);
    if (!action.text) return FAILURE;

    if (stack_push_owned(stack, action) == FAILURE)
    {
        free(action.text);  // avoid leak if push fails
        return FAILURE;
    }
    return SUCCESS;
}

// pop the top action, the caller now owns action->text and must free it
int stack_pop(DynamicArrayStack* stack, Edit_action* action)
{
    if (stack->size == 0) return FAILURE;  // empty stack
    *action = stack->actions[--stack->size];
    return SUCCESS;
}

// free all stored texts and make the stack empty
void stack_clear(DynamicArrayStack* stack)
{
    for (int i = 0; i < stack->size; i++)
    {
        free(stack->actions[i].text);
    }
    stack->size = 0;
}



// text_ops.c

// return the node of the given line number (1-based), NULL if not found
static Node* get_line_node(TextEditor* editor, int line_num)
{
    Node* temp = editor->head;
    for (int i = 1; temp != NULL && i < line_num; i++)
    {
        temp = temp->next;
    }
    return temp;
}

// insert text into a line at column col
static int add_text_to_line(TextEditor* editor, int line_num, int col, const char* text)
{
    Node* node = get_line_node(editor, line_num);
    if (!node) return FAILURE;

    size_t old_len = strlen(node->data);
    size_t add_len = strlen(text);

    // column must be inside the line
    if (col < 0 || (size_t)col > old_len) return FAILURE;

    // make space for the new text
    char* temp = realloc(node->data, old_len + add_len + 1);
    if (!temp) return FAILURE;
    node->data = temp;

    // shift the tail right (+1 also moves '\0'), then copy new text in
    memmove(node->data + col + add_len, node->data + col, old_len - col + 1);
    memcpy(node->data + col, text, add_len);

    return SUCCESS;
}

// delete count characters from a line starting at column col
static int remove_text_from_line(TextEditor* editor, int line_num, int col, int count)
{
    Node* node = get_line_node(editor, line_num);
    if (!node) return FAILURE;

    size_t len = strlen(node->data);

    // range must be fully inside the line
    if (col < 0 || count <= 0 || (size_t)(col + count) > len) return FAILURE;

    // shift the tail left (+1 also moves '\0')
    memmove(node->data + col, node->data + col + count, len - col - count + 1);
    return SUCCESS;
}

// command: insert text at the cursor and record it for undo
int insert_text_at_cursor(TextEditor* editor, char* text, DynamicArrayStack* undo_stack,
                          DynamicArrayStack* redo_stack)
{
    if (!text || text[0] == '\0') return FAILURE;

    // empty editor: create the first (empty) line
    if (editor->head == NULL)
    {
        if (append_line_to_list(editor, "") == FAILURE) return FAILURE;
        editor->cursor     = editor->head;
        editor->cursorLine = 1;
        editor->cursorPos  = 0;
    }

    // remember where the edit happened
    Edit_action action = {INSERT_TEXT, editor->cursorLine, editor->cursorPos,
                          text,        editor->cursorLine, editor->cursorPos};

    if (add_text_to_line(editor, action.line_num, action.col_pos, text) == FAILURE) return FAILURE;

    // cursor moves to the end of the inserted text
    editor->cursorPos += (int)strlen(text);

    // save for undo; a new edit makes the old redo history invalid
    if (stack_push(undo_stack, action) == FAILURE) return FAILURE;
    stack_clear(redo_stack);
    return SUCCESS;
}

// command: undo the last edit
int undo_last_edit(TextEditor* editor, DynamicArrayStack* undo_stack, DynamicArrayStack* redo_stack)
{
    Edit_action action;

    if (stack_pop(undo_stack, &action) == FAILURE)
    {
        fprintf(stderr, "❌ Error: Nothing to undo.\n");
        return FAILURE;
    }

    // apply the opposite of the original edit
    switch (action.type)
    {
        case INSERT_TEXT:  // it was an insert, so delete that text
            remove_text_from_line(editor, action.line_num, action.col_pos,
                                  (int)strlen(action.text));
            break;
        case DELETE_TEXT:  // it was a delete, so put the text back
            add_text_to_line(editor, action.line_num, action.col_pos, action.text);
            break;
        default:  // line-based actions come later
            break;
    }

    // restore the cursor to where it was before the edit
    editor->cursorLine = action.prev_cur_line;
    editor->cursorPos  = action.prev_cur_pos;
    editor->cursor     = get_line_node(editor, editor->cursorLine);

    // move the action to the redo stack (no copy, ownership moves)
    if (stack_push_owned(redo_stack, action) == FAILURE) free(action.text);

    printf("✅ Undo operation successful.\n");
    return SUCCESS;
}

// command: redo the last undone edit
int redo_last_edit(TextEditor* editor, DynamicArrayStack* undo_stack, DynamicArrayStack* redo_stack)
{
    Edit_action action;

    if (stack_pop(redo_stack, &action) == FAILURE)
    {
        fprintf(stderr, "❌ Error: Nothing to redo.\n");
        return FAILURE;
    }

    // apply the original edit again
    switch (action.type)
    {
        case INSERT_TEXT:
            add_text_to_line(editor, action.line_num, action.col_pos, action.text);
            editor->cursorPos = action.col_pos + (int)strlen(action.text);
            break;
        case DELETE_TEXT:
            remove_text_from_line(editor, action.line_num, action.col_pos,
                                  (int)strlen(action.text));
            editor->cursorPos = action.col_pos;
            break;
        default:
            break;
    }

    editor->cursorLine = action.line_num;
    editor->cursor     = get_line_node(editor, editor->cursorLine);

    // move back to the undo stack (do NOT clear redo here)
    if (stack_push_owned(undo_stack, action) == FAILURE) free(action.text);

    printf("✅ Redo operation successful.\n");
    return SUCCESS;
}

static void unlink_and_free_node(TextEditor* editor, Node* target)
{
    if (editor == NULL || target == NULL)
    {
        return;
    }

    if (target->prev != NULL)
    {
        target->prev->next = target->next;
    }
    else
    {
        editor->head = target->next;
    }

    if (target->next != NULL)
    {
        target->next->prev = target->prev;
    }
    else
    {
        editor->tail = target->prev;
    }

    free(target->data);
    free(target);
}

int delete_text(int del_count, TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    if (editor == NULL || undo == NULL || redo == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Invalid editor or stack pointer.\n");
        return FAILURE;
    }

    if (editor->head == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Nothing to delete.\n");
        return FAILURE;
    }

    if (del_count <= 0)
    {
        fflush(stdout);
        fprintf(stderr, "Delete count should be positive.\n");
        return FAILURE;
    }

    size_t total_byte = 0;
    for (Node* curr = editor->head; curr != NULL; curr = curr->next)
    {
        total_byte += strlen(curr->data);
    }

    if ((size_t)del_count > total_byte)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Cannot delete %d characters. Only %zu characters available.\n",
                del_count, total_byte);
        return FAILURE;
    }

    // Allocate buffer to record the exact deleted characters (from start to end of deleted slice)
    char* deleted_buf = (char*)malloc((size_t)del_count + 1);
    if (deleted_buf == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Memory allocation failed for undo record.\n");
        return FAILURE;
    }

    int prev_line          = editor->cursorLine;
    int prev_col           = editor->cursorPos;
    int remaining          = del_count;
    int write_idx          = del_count;
    deleted_buf[write_idx] = '\0';

    Node* curr = editor->tail;
    while (curr != NULL && remaining > 0)
    {
        Node* next_back = curr->prev;
        int   cur_len   = (int)strlen(curr->data);

        if (cur_len <= remaining)
        {
            // Copy entire line into the right end of deleted_buf, then remove node
            write_idx -= cur_len;
            memcpy(deleted_buf + write_idx, curr->data, (size_t)cur_len);
            remaining -= cur_len;
            unlink_and_free_node(editor, curr);
        }
        else
        {
            // Delete only `remaining` characters from the end of this line
            int new_len = cur_len - remaining;
            write_idx -= remaining;
            memcpy(deleted_buf + write_idx, curr->data + new_len, (size_t)remaining);
            curr->data[new_len] = '\0';
            remaining           = 0;
        }

        curr = next_back;
    }

    // Sync cursor and line number cleanly
    if (editor->tail == NULL)
    {
        editor->cursor     = NULL;
        editor->cursorLine = 0;
        editor->cursorPos  = 0;
    }
    else
    {
        int line_idx = 0;
        for (Node* p = editor->head; p != NULL; p = p->next)
        {
            line_idx++;
            if (p == editor->tail)
            {
                break;
            }
        }
        editor->cursor     = editor->tail;
        editor->cursorLine = line_idx;
        editor->cursorPos  = (int)strlen(editor->tail->data);
    }

    Edit_action action;
    action.type          = DELETE_TEXT;
    action.line_num      = editor->cursorLine;
    action.col_pos       = editor->cursorPos;
    action.text          = deleted_buf;
    action.prev_cur_line = prev_line;
    action.prev_cur_pos  = prev_col;

    if (stack_push(undo, action) == FAILURE)
    {
        free(deleted_buf);
        return FAILURE;
    }

    stack_clear(redo);
    return SUCCESS;
}

// org
int delete_text(int del_count, TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    if (editor == NULL || undo == NULL || redo == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Invalid editor or stack pointer\n");
        return FAILURE;
    }

    if (editor->head == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Nothing to delete.\n");
        return FAILURE;
    }

    if (del_count <= 0)
    {
        fflush(stdout);
        fprintf(stderr, "Delete count should be positive.\n");
        return FAILURE;
    }

    if (del_count > editor->cursorPos)
    {
        fflush(stdout);
        fprintf(stderr,
                "❌ Error: Cannot delete %d characters. "
                "Only %d characters available before the cursor.\n",
                del_count, editor->cursorPos);
        return FAILURE;
    }

    Node* node = get_line_node(editor, editor->cursorLine);

    if (node == NULL) return FAILURE;

    // If the deletion would make the line empty,
    //   perform a line deletion instead.
    if ((int)strlen(node->data) == del_count)
    {
        return delete_line(editor, undo, redo);
    }

    int col = editor->cursorPos - del_count;

    char* deleted_buf = malloc(del_count + 1);

    if (deleted_buf == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Memory allocation failed for undo.\n");
        return FAILURE;
    }

    memcpy(deleted_buf, node->data + col, del_count);
    deleted_buf[del_count] = '\0';

    if (remove_text_from_line(editor, editor->cursorLine, col, del_count) == FAILURE)
    {
        free(deleted_buf);
        return FAILURE;
    }

    Edit_action action;

    action.type          = DELETE_TEXT;
    action.line_num      = editor->cursorLine;
    action.col_pos       = col;
    action.text          = deleted_buf;
    action.prev_cur_line = editor->cursorLine;
    action.prev_cur_pos  = editor->cursorPos;

    editor->cursorPos = col;

    if (stack_push_owned(undo, action) == FAILURE)
    {
        free(deleted_buf);
        return FAILURE;
    }

    stack_clear(redo);

    return SUCCESS;
}

int delete_line(TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    if (editor == NULL || undo == NULL || redo == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Invalid editor or stack pointer\n");
        return FAILURE;
    }

    if (editor->head == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Nothing to delete.\n");
        return FAILURE;
    }

    int target_line = editor->cursorLine;
    if (target_line < 1)
    {
        target_line = 1;
    }

    Node* temp         = editor->head;
    int   current_line = 1;
    while (temp->next != NULL && current_line < target_line)
    {
        temp = temp->next;
        current_line++;
    }

    int prev_line = current_line;
    int prev_col  = editor->cursorPos;

    size_t len         = strlen(temp->data);
    char*  deleted_buf = (char*)malloc(len + 1);
    if (deleted_buf == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Memory allocation failed for undo buffer\n");
        return FAILURE;
    }
    strcpy(deleted_buf, temp->data);

    // Choose next cursor target before unlinking: next line if available, else previous line
    Node* next_cursor = (temp->next != NULL) ? temp->next : temp->prev;
    int   next_line_num =
        (temp->next != NULL) ? current_line : (current_line > 1 ? current_line - 1 : 0);

    // Unlink node from doubly linked list
    if (temp->prev != NULL)
    {
        temp->prev->next = temp->next;
    }
    else
    {
        editor->head = temp->next;
    }

    if (temp->next != NULL)
    {
        temp->next->prev = temp->prev;
    }
    else
    {
        editor->tail = temp->prev;
    }

    free(temp->data);
    free(temp);

    // Sync cursor and line/column state
    editor->cursor     = next_cursor;
    editor->cursorLine = next_line_num;
    if (editor->cursor != NULL)
    {
        int line_len      = (int)strlen(editor->cursor->data);
        editor->cursorPos = line_len;
    }
    else
    {
        editor->cursorLine = 0;
        editor->cursorPos  = 0;
    }

    Edit_action action;
    action.type          = DELETE_LINE;
    action.line_num      = prev_line;
    action.col_pos       = 0;
    action.text          = deleted_buf;
    action.prev_cur_line = prev_line;
    action.prev_cur_pos  = prev_col;

    if (stack_push(undo, action) == FAILURE)
    {
        free(deleted_buf);
        return FAILURE;
    }

    stack_clear(redo);
    return SUCCESS;
}

// remove the trailing '\n' from fgets
handle_newline(command);

int handle_command(char* command, TextEditor* editor, DynamicArrayStack* undo_stack,
                   DynamicArrayStack* redo_stack)
{
    // empty input is not an exit
    if (command[0] == '\0') return SUCCESS;

    if (strncmp(command, "insert ", 7) == 0)
        insert_text_at_cursor(editor, command + 7, undo_stack, redo_stack);
    else if (strcmp(command, "undo") == 0)
        undo_last_edit(editor, undo_stack, redo_stack);
    else if (strcmp(command, "redo") == 0)
        redo_last_edit(editor, undo_stack, redo_stack);
}



// clipboard

#include "text_editor.h"

// the clipboard lives here, so open_file()/close_file() (which call free_editor)
// never touch it
static char* clipboard = NULL;

// return a heap copy of the count characters before the cursor, NULL on any error
static char* grab_before_cursor(TextEditor* editor, int count)
{
    if (editor == NULL || editor->head == NULL || editor->cursor == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Nothing to copy.\n");
        return NULL;
    }

    if (count <= 0)
    {
        fflush(stdout);
        fprintf(stderr, "Count should be positive.\n");
        return NULL;
    }

    // only characters before the cursor on the cursor line (same rule as delete)
    if (count > editor->cursorPos)
    {
        fflush(stdout);
        fprintf(stderr,
                "❌ Error: Cannot take %d characters. Only %d characters available "
                "before the cursor.\n",
                count, editor->cursorPos);
        return NULL;
    }

    char* buf = (char*)malloc((size_t)count + 1);

    if (buf == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Memory allocation failed for clipboard.\n");
        return NULL;
    }

    memcpy(buf, editor->cursor->data + (editor->cursorPos - count), (size_t)count);
    buf[count] = '\0';

    return buf;
}

// copy the count characters before the cursor into the clipboard
int copy_text(int count, TextEditor* editor)
{
    char* buf = grab_before_cursor(editor, count);

    if (buf == NULL) return FAILURE;

    // replace the old clipboard only after the new copy succeeded
    free(clipboard);
    clipboard = buf;

    return SUCCESS;
}

// copy the count characters before the cursor, then delete them (undoable)
int cut_text(int count, TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    char* buf = grab_before_cursor(editor, count);

    if (buf == NULL) return FAILURE;

    // delete_text records the DELETE_TEXT action for undo/redo
    if (delete_text(count, editor, undo, redo) == FAILURE)
    {
        free(buf);
        return FAILURE;
    }

    free(clipboard);
    clipboard = buf;

    return SUCCESS;
}

// insert the clipboard at the cursor (undoable)
int paste_text(TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    if (clipboard == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Clipboard is empty.\n");
        return FAILURE;
    }

    // insert_text_at_cursor records the INSERT_TEXT action for undo/redo
    return insert_text_at_cursor(editor, clipboard, undo, redo);
}

// call once before the program exits
void free_clipboard(void)
{
    free(clipboard);
    clipboard = NULL;
}

*/
