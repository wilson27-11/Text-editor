#include "text_editor.h"

static char* clipboard = NULL;

static char* get_before_cursor(TextEditor* editor, int count)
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

    char* buf = malloc(count + 1);

    if(buf == NULL)
    {
        fflush(stdout);
        fprintf(stdout, "Error: Memory allocation failed for clipboard.\n");
        return NULL;
    }

    memcpy(buf, editor->cursor->data + (editor->cursorPos - count), count);
    buf[count] = '\0';

    return buf;
}

// copy the count of characters before cursor
int copy_text(TextEditor* editor, int count)
{
    char* buf = get_before_cursor(editor, count);

    if (buf == NULL) return FAILURE;

    // replace the old clipboard olny after the new copy done
    free(clipboard);
    clipboard = buf;

    return SUCCESS;
}

// cut the count of characters before cursor
int cut_text(TextEditor* editor, int count, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    char* buf = get_before_cursor(editor, count);

    if (buf == NULL) return FAILURE;

    // delete records
    if(delete_text(count, editor, undo, redo) == FAILURE)
    {
        free(buf);
        return FAILURE;
    }

    // replace the old clipboard olny after the new copy done
    free(clipboard);
    clipboard = buf;

    return SUCCESS;
}

// paste the text at cursor position
int paste_text(TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    if(clipboard == NULL)
    {
        fflush(stdout);
        fprintf(stderr, "❌ Error: Clipboard is empty.\n");
        return FAILURE;
    }

    return insert_text_at_cursor(editor, clipboard, undo, redo);
}


void free_clipboard(void)
{
    free(clipboard);
    clipboard = NULL;
}
