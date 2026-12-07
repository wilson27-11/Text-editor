#include "text_editor.h"

// display text
void display_text(TextEditor* editor)
{
    if(editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "Empty list\n");
        return;
    }

    Node* temp = editor->head;
    int   line_count = 1;

    while (temp != NULL)
    {
        printf("Line %d: %s\n", line_count++, temp->data);
        temp = temp->next;
    }
}


// show cursor position
void show_cursor_position(TextEditor* editor)
{
    if (editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "Empty list\n");
        return;
    }

    printf("Cursor position: Line %d, Column %d\n", editor->cursorLine, editor->cursorPos);
}


// find text
void find_text(TextEditor* editor, char* text)
{
    if (editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "Empty list\n");
        return;
    }

    // an empty pattern would match at every position
    if (text == NULL || text[0] == '\0')
    {
        fprintf(stderr, "Usage: find <text>\n");
        return;
    }

    Node* temp = editor->head;
    int line_count = 0, found = 0;

    while(temp != NULL)
    {
        line_count++;

        for (const char* p = strstr(temp->data, text); p != NULL; p = strstr(p + 1, text))
        {
            printf("🔍 Found \" %s \" at Line %d, Column %d\n", text, line_count,
                   (int)(p - temp->data) + 1);
            found++;
        }

        temp = temp->next;
    }

    if(found)
       printf("✅ Search completed. %d matches found.\n", found);
    else
        fprintf(stderr, "Error: The word \" %s \" was not found in the list\n", text);
}

// replace text
void replace_text(TextEditor* editor, char* str, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    if (editor == NULL || str == NULL || undo == NULL || redo == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor or arguments\n");
        return;
    }

    if (editor->head == NULL)
    {
        fprintf(stderr, "Empty list\n");
        return;
    }

    char  find_text[256], rep_text[256];

    if(sscanf(str, "%255s %255s", find_text, rep_text) != 2)
    {
        fprintf(stderr, "Usage: <old_text> <new_text>\n");
        return;
    }

    size_t find_len = strlen(find_text);
    size_t rep_len  = strlen(rep_text);
    int    found    = 0;
    int    failed   = 0;
    int    line_no  = 1;            // 1-based, same as the undo code
    int    start    = undo->size;   // where this command action begin

    for (Node* temp = editor->head; temp != NULL; temp = temp->next, line_no++)
    {
        if(temp->data == NULL) continue;

        const char* src = temp->data;

        // count match on this line
        size_t count = 0;

        // count the matching text in the line
        for (const char* p = src; (p = strstr(p, find_text)) != NULL; p += find_len)
        {
            count++;
        }

        // skip when nothing match
        if(count == 0) continue;

        // new_len = total len - old text len + new text len
        size_t new_len = strlen(src) - count * find_len + count * rep_len;
        char*  buf     = malloc(new_len + 1);

        if(buf == NULL)
        {
            fprintf(stderr, "Error: Memory allocation failed\n");
            failed = 1;
            break;
        }

        char* dst = buf;
        const char* p   = src;
        const char* hit;

        // hit = strstr will give starting address of find text
        while((hit = strstr(p, find_text)) != NULL)
        {
            // copy the data before first find text to dst
            size_t n = (size_t)(hit - p);
            memcpy(dst, p, n);
            dst += n;

            // copy the replace text in dst
            memcpy(dst, rep_text, rep_len);
            dst += rep_len;
            p = hit + find_len;
        }
        strcpy(dst, p);

        // record the old text for undo, the sack takes ownership
        // so don't free it
        Edit_action action = {0};
        action.type        = REPLACE_LINE;
        action.line_num    = line_no;
        action.text        = temp->data;
        action.prev_cur_line = editor->cursorLine;
        action.prev_cur_pos  = editor->cursorPos;

        if(stack_push_owned(undo, action) == FAILURE)
        {
            fprintf(stderr, "Error: memory allocation failed\n");
            // temp->data still hold the old text
            free(buf);
            failed = 1;
            break;
        }

        temp->data = buf;
        found += (int)count;

        // new edit invalidates redo history
        stack_clear(redo);
    }

    // col_pos is unused for REPLACE_LINE, so use it to store how many action
    // belong to this command, undo/redo pop that many in one go
    int cmd_count = undo->size - start;

    for (int i = start; i < undo->size; i++)
    {
        undo->actions[i].col_pos = cmd_count;
    }

    // cursor column may now be past the end of shorter line
    if(found && editor->cursor)
    {
        int len = strlen(editor->cursor->data);
        if (editor->cursorPos > len)
            editor->cursorPos = len;
    }

    if (found)
    {
       printf("🔄 Replacing \" %s \" with \" %s \"...\n", find_text, rep_text);
       printf("✅ Replaced %d occurrences.\n", found);
    }
    else if(!failed)
        fprintf(stderr, "Error: The word \" %s \" was not found in the list\n", find_text);
}
