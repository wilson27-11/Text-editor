#include "text_editor.h"

// move cursor up
void move_cursor_up(TextEditor* editor)
{
    if(editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "❌ Error: Nothing to move\n");
        return;
    }

    if(editor->cursor->prev == NULL)
    {
        fprintf(stderr, "Cursor already at the first line\n");

        return;
    }

    editor->cursor = editor->cursor->prev;
    editor->cursorLine--;

    int new_len = strlen(editor->cursor->data);

    if (editor->cursorPos > new_len)
        editor->cursorPos = new_len;

    printf("Move cursor up done successfully\n");
}

// move cursor down
void move_cursor_down(TextEditor* editor)
{
    if (editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "❌ Error: Nothing to move\n");
        return;
    }

    if (editor->cursor->next == NULL)
    {
        fprintf(stderr, "Cursor already at the last line\n");

        return;
    }

    editor->cursor = editor->cursor->next;
    editor->cursorLine++;

    int new_len = strlen(editor->cursor->data);

    if (editor->cursorPos > new_len) editor->cursorPos = new_len;

    printf("Move cursor down done successfully\n");
}

// move cursor left
void move_cursor_left(TextEditor* editor)
{
    if (editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "❌ Error: Nothing to move\n");
        return;
    }

    if (editor->cursorPos == 0 && editor->cursor->prev == NULL)
    {
        fprintf(stderr, "Cursor already at the start\n");

        return;
    }
    else if(editor->cursorPos == 0)
    {
        int new_len = strlen(editor->cursor->prev->data);
        editor->cursorPos = new_len;
        editor->cursorLine--;
        editor->cursor = editor->cursor->prev;
    }
    else
    {
        editor->cursorPos--;
    }

    printf("Move cursor left done successfully\n");
}

// move cursor right
void move_cursor_right(TextEditor* editor)
{
    if (editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "❌ Error: Nothing to move\n");
        return;
    }

    int old_len = strlen(editor->cursor->data);

    if (editor->cursorPos == old_len && editor->cursor->next == NULL)
    {
        fprintf(stderr, "Cursor already at the end\n");

        return;
    }
    else if (editor->cursorPos == old_len)
    {
        editor->cursorPos = 0;
        editor->cursorLine++;
        editor->cursor = editor->cursor->next;
    }
    else
    {
        editor->cursorPos++;
    }

    printf("Move cursor right done successfully\n");
}

// jump to start of the line
void jump_to_start_of_line(TextEditor* editor)
{
    if (editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "❌ Error: Nothing to jump\n");
        return;
    }

    editor->cursorPos = 0;

    printf("Successfully jumped to start of the line\n");
}

// jump to end of the line
void jump_to_end_of_line(TextEditor* editor)
{
    if (editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "❌ Error: Nothing to jump\n");
        return;
    }

    editor->cursorPos = strlen(editor->cursor->data);

    printf("Successfully jumped to end of the line\n");
}

// jump to start of the file
void jump_to_start_of_file(TextEditor* editor)
{
    if (editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "❌ Error: Nothing to jump\n");
        return;
    }

    editor->cursor    = editor->head;
    editor->cursorLine = 1;
    editor->cursorPos = 0;

    printf("Successfully jumped to start of the file\n");
}

// jump to end of the file
void jump_to_end_of_file(TextEditor* editor)
{
    if (editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "❌ Error: Nothing to jump\n");
        return;
    }

    Node* temp = editor->head;
    int   line = 0;
    int   col  = 0;

    while(temp != NULL)
    {
        line++;
        col  = strlen(temp->data);

        temp = temp->next;
    }

    editor->cursor = editor->tail;
    editor->cursorLine = line;
    editor->cursorPos  = col;

    printf("Successfully jumped to end of the file\n");
}
