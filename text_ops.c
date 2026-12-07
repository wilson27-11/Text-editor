#include "text_editor.h"

// Append data at last in dll
int append_line(TextEditor* editor, const char* line)
{
    Node* new = (Node*)malloc(sizeof(Node));

    if (new == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Memory allocation fail for line node\n");
        return FAILURE;
    }

    new->data = (char*)malloc(strlen(line) + 1);

    if (new->data == NULL)
    {
        free(new);
        fflush(stdout);
        fprintf(stderr, "Error: memory allocation failed for line content\n");
        return FAILURE;
    }

    strcpy(new->data, line);
    new->next = NULL;
    new->prev = editor->tail;

    // for not empty, add at last
    if (editor->tail != NULL) editor->tail->next = new;
    // for empty
    else
        editor->head = new;

    editor->tail = new;

    return SUCCESS;
}

// Menu
void display_menu()
{
    printf("\n==============================================================================\n");
    printf("                       TEXT EDITOR v1.0\n");
    printf("==============================================================================\n");
    printf("Commands:\n");
    printf("\n");
    printf("1.Editing\n");
    printf("  * insert <text>          Insert text at the cursor\n");
    printf("  * insert                 Then type the next line to add it as a new line\n");
    printf("  * delete <num_chars>     Delete characters before the cursor\n");
    printf("  * deleteLine             Delete the cursor line\n");
    printf("  * copy <num_chars>       Copy characters before the cursor\n");
    printf("  * cut <num_chars>        Cut characters before the cursor\n");
    printf("  * paste                  Paste the clipboard at the cursor\n");
    printf("  * undo                   Undo the last edit\n");
    printf("  * redo                   Redo the last undone edit\n");
    printf("\n");
    printf("2.Cursor\n");
    printf("  * moveCursorUp           Move up one line\n");
    printf("  * moveCursorDown         Move down one line\n");
    printf("  * moveCursorLeft         Move left one character\n");
    printf("  * moveCursorRight        Move right one character\n");
    printf("  * jumpToStartOfLine      Jump to the start of the line\n");
    printf("  * jumpToEndOfLine        Jump to the end of the line\n");
    printf("  * jumpToStartOfFile      Jump to the start of the file\n");
    printf("  * jumpToEndOfFile        Jump to the end of the file\n");
    printf("  * showCursorPosition     Show the cursor line and column\n");
    printf("\n");
    printf("3.Search\n");
    printf("  * find <text>            Find every match of the text\n");
    printf("  * replace <old> <new>    Replace every <old> word with <new>\n");
    printf("\n");
    printf("4.Files (.txt only)\n");
    printf("  * open <file.txt>        Load a file into the editor\n");
    printf("  * save <file.txt>        Save the editor content to a file\n");
    printf("  * close                  Close the file and clear the editor\n");
    printf("\n");
    printf("5.Display\n");
    printf("  * print                  Display the text and cursor position\n");
    printf("  * displayText            Display the text only\n");
    printf("  * help                   Show this menu\n");
    printf("  * exit                   Quit and free memory\n");
    printf("==============================================================================\n");
}

// Print
int print_data(TextEditor* editor)
{
    if (editor->head == NULL) return FAILURE;

    Node* temp       = editor->head;
    int   line_count = 1;

    while (temp != NULL)
    {
        printf("Line %d: %s\n", line_count++, temp->data);
        temp = temp->next;
    }

    printf("Cursor position: Line %d, Column %d\n", editor->cursorLine, editor->cursorPos);

    return SUCCESS;
}


// return the node of the given line number (1-based)
static Node* get_line_node(TextEditor* editor, int line_num)
{
    Node* temp = editor->head;

    for (int i = 1; temp != NULL && i < line_num; i++) temp = temp->next;

    return temp;
}


// insert text into a line at column
static int add_text_to_line(TextEditor* editor, int line_num, int col, const char* text)
{
    Node* node = get_line_node(editor, line_num);

    if (!node) return FAILURE;

    size_t old_len = strlen(node->data);
    size_t add_len = strlen(text);

    // column must be inside the line
    if (col < 0 || (size_t)col > old_len) return FAILURE;

    char* temp = realloc(node->data, old_len + add_len + 1);

    if (!temp) return FAILURE;

    node->data = temp;

    // shift the tail right (+1 also moves '\0')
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


// insert a new line node so that it becomes line number line_num (1-based)
static int insert_line_at(TextEditor* editor, int line_num, const char* text)
{
    if (line_num < 1) return FAILURE;

    Node* where = get_line_node(editor, line_num);  // NULL => append at end

    // make sure line_num is at most (count + 1)
    if (where == NULL)
    {
        int count = 0;
        for (Node* p = editor->head; p != NULL; p = p->next) count++;
        if (line_num != count + 1) return FAILURE;
    }

    Node* new = (Node*)malloc(sizeof(Node));
    if (!new) return FAILURE;

    new->data = (char*)malloc(strlen(text) + 1);
    if (!new->data)
    {
        free(new);
        return FAILURE;
    }
    strcpy(new->data, text);

    if (where == NULL)
    {
        // append at the end
        new->next = NULL;
        new->prev = editor->tail;
        if (editor->tail)
            editor->tail->next = new;
        else
            editor->head = new;
        editor->tail = new;
    }
    else
    {
        // insert before 'where'
        new->next = where;
        new->prev = where->prev;
        if (where->prev)
            where->prev->next = new;
        else
            editor->head = new;
        where->prev = new;
    }

    return SUCCESS;
}


// unlink and free the node at line_num; cursor goes to the next line
// (or the previous one if the last line was removed)
static int remove_line_at(TextEditor* editor, int line_num)
{
    Node* target = get_line_node(editor, line_num);

    if (!target) return FAILURE;

    Node* next_cur  = (target->next != NULL) ? target->next : target->prev;
    int   next_line = (target->next != NULL) ? line_num : (line_num > 1 ? line_num - 1 : 0);

    if (target->prev != NULL)
        target->prev->next = target->next;
    else
        editor->head = target->next;

    if (target->next != NULL)
        target->next->prev = target->prev;
    else
        editor->tail = target->prev;

    free(target->data);
    free(target);

    editor->cursor     = next_cur;
    editor->cursorLine = next_line;
    editor->cursorPos  = next_cur ? (int)strlen(next_cur->data) : 0;

    return SUCCESS;
}


// add a whole new line below the cursor line, record for undo
int insert_new_line(TextEditor* editor, char* text, DynamicArrayStack* undo,
                    DynamicArrayStack* redo)
{
    int new_line  = editor->head ? editor->cursorLine + 1 : 1;
    int prev_line = editor->cursorLine;
    int prev_pos  = editor->cursorPos;

    if (insert_line_at(editor, new_line, text) == FAILURE) return FAILURE;

    editor->cursor     = get_line_node(editor, new_line);
    editor->cursorLine = new_line;
    editor->cursorPos  = (int)strlen(text);

    Edit_action action = {INSERT_LINE, new_line, 0, text, prev_line, prev_pos};

    // stack_push copies the text; if it fails, take the line back out
    if (stack_push(undo, action) == FAILURE)
    {
        remove_line_at(editor, new_line);
        editor->cursorLine = prev_line;
        editor->cursorPos  = prev_pos;
        editor->cursor     = get_line_node(editor, prev_line);
        return FAILURE;
    }

    stack_clear(redo);
    return SUCCESS;
}


// insert text at the cursor and record it for undo
int insert_text_at_cursor(TextEditor* editor, char* text, DynamicArrayStack* undo_stack,
                          DynamicArrayStack* redo_stack)
{
    if (!text || text[0] == '\0') return FAILURE;

    // empty editor, create the first line(empty)
    if (editor->head == NULL)
    {
        if (append_line(editor, "") == FAILURE) return FAILURE;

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

    // save for undo (stack_push makes its own copy of text)
    if (stack_push(undo_stack, action) == FAILURE) return FAILURE;

    // new edit makes the old redo history invalid
    stack_clear(redo_stack);

    return SUCCESS;
}


// delete del_count characters before the cursor (same line), record for undo
int delete_text(int del_count, TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    if (editor == NULL || undo == NULL || redo == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Invalid editor or stack pointer\n");
        return FAILURE;
    }

    // there is no data to delete
    if (editor->head == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Nothing to delete.\n");
        return FAILURE;
    }

    // count should be positive
    if (del_count <= 0)
    {
        fflush(stdout);
        fprintf(stderr, "Delete count should be positive.\n");
        return FAILURE;
    }

    // only characters before the cursor on the cursor line can be deleted
    if (del_count > editor->cursorPos)
    {
        fflush(stdout);
        fprintf(stderr,
                "❌ Error: Cannot delete %d characters. Only %d characters available "
                "before the cursor.\n",
                del_count, editor->cursorPos);
        return FAILURE;
    }

    Node* node = get_line_node(editor, editor->cursorLine);
    if (node == NULL) return FAILURE;

    // if deletion would make the line empty,
    // perform a delete line
    if((int)strlen(node->data) == del_count)
    {
        return delete_line(editor, undo, redo);
    }

    int col = editor->cursorPos - del_count;

    // save the text that will be deleted
    char* deleted_buf = (char*)malloc((size_t)del_count + 1);
    if (deleted_buf == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Memory allocation failed for undo.\n");
        return FAILURE;
    }
    memcpy(deleted_buf, node->data + col, (size_t)del_count);
    deleted_buf[del_count] = '\0';

    if (remove_text_from_line(editor, editor->cursorLine, col, del_count) == FAILURE)
    {
        free(deleted_buf);
        return FAILURE;
    }

    // line became empty
    node = get_line_node(editor, editor->cursorLine);

    if (node && strlen(node->data) == 0)
    {
        remove_line_at(editor, editor->cursorLine);

        /* adjust cursor */
        if (editor->head == NULL)
        {
            editor->cursor     = NULL;
            editor->cursorLine = 0;
            editor->cursorPos  = 0;
        }
        else
        {
            if (editor->cursorLine > 1) editor->cursorLine--;

            editor->cursor    = get_line_node(editor, editor->cursorLine);
            editor->cursorPos = 0;
        }
    }

    Edit_action action;
    action.type          = DELETE_TEXT;
    action.line_num      = editor->cursorLine;
    action.col_pos       = col;
    action.text          = deleted_buf;  // ownership goes to the stack
    action.prev_cur_line = editor->cursorLine;
    action.prev_cur_pos  = editor->cursorPos;

    editor->cursorPos = col;

    // stack_push_owned: no extra copy, so nothing leaks
    if (stack_push_owned(undo, action) == FAILURE)
    {
        free(deleted_buf);
        return FAILURE;
    }

    stack_clear(redo);

    return SUCCESS;
}


// delete the current cursor line
int delete_line(TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    if (editor == NULL || undo == NULL || redo == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Invalid editor or stack pointer\n");
        return FAILURE;
    }

    // there is no data to delete
    if (editor->head == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Nothing to delete.\n");
        return FAILURE;
    }

    int target_line = editor->cursorLine;
    if (target_line < 1) target_line = 1;

    Node* node = get_line_node(editor, target_line);
    if (node == NULL)
    {
        // cursor line is beyond the end, use the last line
        node        = editor->tail;
        target_line = 1;
        for (Node* p = editor->head; p != editor->tail; p = p->next) target_line++;
    }

    char* deleted_buf = (char*)malloc(strlen(node->data) + 1);
    if (deleted_buf == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "Error: Memory allocation failed for undo buffer\n");
        return FAILURE;
    }
    strcpy(deleted_buf, node->data);

    int prev_col = editor->cursorPos;

    remove_line_at(editor, target_line);

    Edit_action action;
    action.type          = DELETE_LINE;
    action.line_num      = target_line;
    action.col_pos       = 0;
    action.text          = deleted_buf;  // ownership goes to the stack
    action.prev_cur_line = target_line;
    action.prev_cur_pos  = prev_col;

    if (stack_push_owned(undo, action) == FAILURE)
    {
        free(deleted_buf);
        return FAILURE;
    }

    stack_clear(redo);

    return SUCCESS;
}


// swap a line's text with the action's text; works for both undo and redo
static int swap_line_text(TextEditor* editor, Edit_action* action)
{
    Node* node = get_line_node(editor, action->line_num);

    if (node == NULL) return FAILURE;

    // swap the data
    char* current = node->data;
    node->data    = action->text;
    action->text  = current;

    return SUCCESS;
}


// undo or redo a whole replace command; 'first' is already popped from 'from'
static int apply_replace_group(TextEditor* editor, Edit_action first, DynamicArrayStack* from,
                               DynamicArrayStack* to)
{
    Edit_action action    = first;
    int         remaining = first.col_pos;  // actions in this command, including this one

    while (1)
    {
        if (swap_line_text(editor, &action) == FAILURE)
        {
            free(action.text);
            return FAILURE;
        }

        // action.text is now the text that left the list; if the push fails,
        // free it (the list stays consistent, only the history entry is lost)
        if (stack_push_owned(to, action) == FAILURE)
        {
            free(action.text);
            return FAILURE;
        }

        if (--remaining <= 0) break;

        if (stack_pop(from, &action) == FAILURE) break;
    }

    // the cursor column may be past the end of a shorter line
    if (editor->cursor)
    {
        int len = (int)strlen(editor->cursor->data);
        if (editor->cursorPos > len) editor->cursorPos = len;
    }

    return SUCCESS;
}


// undo the last edit
int undo_last_edit(TextEditor* editor, DynamicArrayStack* undo_stack, DynamicArrayStack* redo_stack)
{
    Edit_action action;

    if (stack_pop(undo_stack, &action) == FAILURE)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Nothing to undo.\n");
        return FAILURE;
    }

    if (action.type == REPLACE_LINE)
    {
        if (apply_replace_group(editor, action, undo_stack, redo_stack) == FAILURE)
        {
            fflush(stdout);
            fprintf(stderr, "❌ Error: Undo failed.\n");
            return FAILURE;
        }
        return SUCCESS;
    }

    int status = FAILURE;

    // apply the opposite of the original edit
    switch (action.type)
    {
        case INSERT_TEXT:
            status = remove_text_from_line(editor, action.line_num, action.col_pos,
                                           (int)strlen(action.text));
            break;

        case INSERT_LINE:
            status = remove_line_at(editor, action.line_num);
            break;

        case DELETE_TEXT:
            status = add_text_to_line(editor, action.line_num, action.col_pos, action.text);
            break;

        case DELETE_LINE:
            status = insert_line_at(editor, action.line_num, action.text);
            break;

        default:
            break;
    }

    if (status == FAILURE)
    {
        // could not undo; drop the action so the stacks stay consistent
        free(action.text);
        fflush(stdout);
        fprintf(stderr, "❌ Error: Undo failed.\n");
        return FAILURE;
    }

    // restore the cursor to where it was before the edit
    editor->cursorLine = action.prev_cur_line;
    editor->cursorPos  = action.prev_cur_pos;
    editor->cursor     = get_line_node(editor, editor->cursorLine);

    // move the action to the redo stack (no copy, ownership move)
    if (stack_push_owned(redo_stack, action) == FAILURE) free(action.text);

    return SUCCESS;
}


// redo the last edit
int redo_last_edit(TextEditor* editor, DynamicArrayStack* undo_stack, DynamicArrayStack* redo_stack)
{
    Edit_action action;

    if (stack_pop(redo_stack, &action) == FAILURE)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Nothing to redo.\n");
        return FAILURE;
    }

    if (action.type == REPLACE_LINE)
    {
        if (apply_replace_group(editor, action, redo_stack, undo_stack) == FAILURE)
        {
            fflush(stdout);
            fprintf(stderr, "❌ Error: Redo failed.\n");
            return FAILURE;
        }
        return SUCCESS;
    }

    int status = FAILURE;

    // apply the original edit again
    switch (action.type)
    {
        case INSERT_TEXT:
            status = add_text_to_line(editor, action.line_num, action.col_pos, action.text);
            if (status == SUCCESS)
            {
                editor->cursorLine = action.line_num;
                editor->cursorPos  = action.col_pos + (int)strlen(action.text);
                editor->cursor     = get_line_node(editor, editor->cursorLine);
            }
            break;

        case INSERT_LINE:
            status = insert_line_at(editor, action.line_num, action.text);
            if (status == SUCCESS)
            {
                editor->cursorLine = action.line_num;
                editor->cursorPos  = (int)strlen(action.text);
                editor->cursor     = get_line_node(editor, action.line_num);
            }
            break;

        case DELETE_TEXT:
            status = remove_text_from_line(editor, action.line_num, action.col_pos,
                                           (int)strlen(action.text));
            if (status == SUCCESS)
            {
                editor->cursorLine = action.line_num;
                editor->cursorPos  = action.col_pos;
                editor->cursor     = get_line_node(editor, editor->cursorLine);
            }
            break;

        case DELETE_LINE:
            // remove_line_at also sets the cursor
            status = remove_line_at(editor, action.line_num);
            break;

        default:
            break;
    }

    if (status == FAILURE)
    {
        free(action.text);
        fflush(stdout);
        fprintf(stderr, "❌ Error: Redo failed.\n");
        return FAILURE;
    }

    // move back to the undo stack (do not clear redo here)
    if (stack_push_owned(undo_stack, action) == FAILURE) free(action.text);

    return SUCCESS;
}


void free_editor(TextEditor* editor)
{
    Node* temp = editor->head;

    while (temp != NULL)
    {
        Node* next = temp->next;  // save before freeing
        free(temp->data);
        free(temp);
        temp = next;
    }
    editor->head = editor->tail = editor->cursor = NULL;
}

