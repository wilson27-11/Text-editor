#include "text_editor.h"

// Initialize
void initialize_stack(DynamicArrayStack* stack, int init_capacity)
{
    if (!stack) return;

    if (init_capacity <= 16) init_capacity = 16;

    stack->actions = (Edit_action*)malloc((size_t)init_capacity * sizeof(Edit_action));

    if(!stack->actions)
    {
        stack->size = 0;
        stack->capacity = 0;
        fprintf(stderr, "Error: Fail to allocate memory for undo/redo stack.\n");

        return;
    }

    stack->size = 0;
    stack->capacity = init_capacity;
}

void initialize_editor(TextEditor* editor, DynamicArrayStack* undo_stack,
                                              DynamicArrayStack* redo_stack)
{
    editor->head = NULL;
    editor->tail = NULL;
    editor->cursor = NULL;
    editor->cursorLine = 1;
    editor->cursorPos  = 0;

    initialize_stack(undo_stack, 16);
    initialize_stack(redo_stack, 16);
}

// handle new line
static void handle_newline(char* str)
{
    if (!str) return;

    size_t len = strlen(str);

    if (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r'))
    {
        str[--len] = '\0';
    }
}

// command
int handle_command(char* command, TextEditor* editor, DynamicArrayStack* undo_stack, DynamicArrayStack* redo_stack)
{

    handle_newline(command);

    // skip empty line
    if (command[0] == '\0') return FAILURE;

    // help
    if(strcmp(command, "help") == 0)
    {
        display_menu();
    }

    // print
    else if (strcmp(command, "print") == 0)
    {
        // print data
        if (print_data(editor) == FAILURE)
        {
            fprintf(stderr, "Empty List\n");
        }
    }

    // insert with no text: read the next input line as a new line
    else if (strcmp(command, "insert") == 0 || strcmp(command, "insert ") == 0)
    {
        char line[MAX_SIZE];

        if (fgets(line, sizeof(line), stdin) == NULL) return FAILURE;

        handle_newline(line);

        if (strlen(line) == 0)
        {
            printf("Empty line ignored.\n");
            return SUCCESS;
        }

        if (insert_new_line(editor, line, undo_stack, redo_stack) == SUCCESS)
            printf("✅ Text inserted successfully.\n");

        /*
        char line[MAX_SIZE];

        if (fgets(line, sizeof(line), stdin) == NULL) return FAILURE;

        handle_newline(line);

        if (insert_new_line(editor, line, undo_stack, redo_stack) == SUCCESS)
            printf("✅ Text inserted successfully.\n");
        */
    }

    // insert
    else if (strncmp(command, "insert ", 7) == 0)
    {
        if(insert_text_at_cursor(editor, command + 7, undo_stack, redo_stack) == SUCCESS)
            printf("✅ Text inserted successfully.\n");

    }

    // undo
    else if(strcmp(command, "undo") == 0)
    {
        if(undo_last_edit(editor, undo_stack, redo_stack) == SUCCESS)
            printf("✅ Undo operation successful.\n");
    }

    // redo
    else if(strcmp(command, "redo") == 0)
    {
        if(redo_last_edit(editor, undo_stack, redo_stack) == SUCCESS)
            printf("✅ Redo operation successful.\n");
    }

    // delete
    else if(strncmp(command, "delete ", 7) == 0)
    {
        int n = atoi(command + 7);
        if(delete_text(n, editor, undo_stack, redo_stack) == SUCCESS)
            printf("✅ Deleted %d characters successfully.\n", n);
    }

    // delete line
    else if(strcmp(command, "deleteLine") == 0)
    {
        if(delete_line(editor, undo_stack, redo_stack) == SUCCESS)
            printf("✅ Line Deleted successfully.\n");
    }

    // open
    else if(strncmp(command, "open ", 5) == 0)
    {
        open_file(editor, command + 5, undo_stack, redo_stack);
    }

    // save
    else if(strncmp(command , "save ", 5) == 0)
    {
        save_file(editor, command + 5);
    }

    // close
    else if (strcmp(command, "close") == 0)
    {
        close_file(editor, undo_stack, redo_stack);
    }

    // move cursor up
    else if(strcmp(command, "moveCursorUp") == 0)
    {
        move_cursor_up(editor);
    }

    // move cursor down
    else if (strcmp(command, "moveCursorDown") == 0)
    {
        move_cursor_down(editor);
    }

    // move cursor left
    else if (strcmp(command, "moveCursorLeft") == 0)
    {
        move_cursor_left(editor);
    }

    // move cursor right
    else if (strcmp(command, "moveCursorRight") == 0)
    {
        move_cursor_right(editor);
    }

    // jump to start of the line
    else if (strcmp(command, "jumpToStartOfLine") == 0)
    {
        jump_to_start_of_line(editor);
    }

    // jump to end of the line
    else if (strcmp(command, "jumpToEndOfLine") == 0)
    {
        jump_to_end_of_line(editor);
    }
    // jump to start of the file
    else if (strcmp(command, "jumpToStartOfFile") == 0)
    {
        jump_to_start_of_file(editor);
    }
    // jump to end of the file
    else if (strcmp(command, "jumpToEndOfFile") == 0)
    {
        jump_to_end_of_file(editor);
    }

    // display text
    else if (strcmp(command, "displayText") == 0)
    {
        display_text(editor);
    }

    // show cursor position
    else if (strcmp(command, "showCursorPosition") == 0)
    {
        show_cursor_position(editor);
    }

    // find text
    else if (strncmp(command, "find ", 5) == 0)
    {
        find_text(editor, command + 5);
    }

    // replace text
    else if (strncmp(command, "replace ", 8) == 0)
    {
        replace_text(editor, command + 8, undo_stack, redo_stack);
    }

    // copy the count of characters before cursor
    else if(strncmp(command, "copy ", 5) == 0)
    {
        int n = atoi(command + 5);
        if(copy_text(editor, n) == SUCCESS)
            printf("✅ Copied %d characters.\n", n);
    }

    // cut the count of characters before cursor
    else if (strncmp(command, "cut ", 4) == 0)
    {
        int n = atoi(command + 4);
        if(cut_text(editor, n, undo_stack, redo_stack) == SUCCESS)
            printf("✅ Cut %d characters.\n", n);

    }

    // paste the text at cursor position
    else if (strcmp(command, "paste") == 0)
    {
        if(paste_text(editor, undo_stack, redo_stack) == SUCCESS)
            printf("✅ Pasted successfully.\n");
    }

    // exit
    else if(strcmp(command, "exit") == 0)
    {
        printf("👋 Goodbye! Thank you for using Text Editor v1.0\n");
        return EXIT_EDITOR;
    }

    else
    {
        printf("❌ Error: Unknown command '%s'.\nType 'help' for available commands.\n", command);
    }

    return SUCCESS;
}
