#include "text_editor.h"

int file_open_flag = 0;

// load the file content (lines of any length)
void open_file(TextEditor* editor, char* file_name, DynamicArrayStack* undo,
               DynamicArrayStack* redo)
{
    if (editor == NULL || file_name == NULL)
    {
        fprintf(stderr, "Error: Invalid editor or file name\n");
        return;
    }

    // check the extension
    char const* ext = strrchr(file_name, '.');

    if (ext == NULL || strcmp(ext, ".txt") != 0)
    {
        fflush(stdout);
        fprintf(stderr, "File extension should be .txt\n");
        return;
    }

    FILE* fp = fopen(file_name, "r");

    if (fp == NULL)
    {
        fprintf(stderr, "❌ Error: File '%s' not found.\n", file_name);
        return;
    }

    free_editor(editor);
    editor->head       = NULL;
    editor->cursor     = NULL;
    editor->cursorLine = 1;
    editor->cursorPos  = 0;

    if (undo != NULL) stack_clear(undo);
    if (redo != NULL) stack_clear(redo);

    char*   buf = NULL;
    size_t  cap = 0;
    ssize_t len;
    int     line_count = 0;
    int     char_count = 0;

    while ((len = getline(&buf, &cap, fp)) != -1)
    {
        // strip \n and \r
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) buf[--len] = '\0';

        if (append_line(editor, buf) == FAILURE) break;

        char_count += (int)len;
        line_count++;
    }

    free(buf);
    fclose(fp);

    // Cursor position at the start of the loaded file
    editor->cursor     = editor->head;
    editor->cursorLine = editor->head ? 1 : 0;
    editor->cursorPos  = 0;

    printf("✅ File '%s' opened successfully\n", file_name);
    printf("📄 Loaded %d lines, %d characters\n", line_count, char_count);

    file_open_flag = 1;
}

// save the content in a file
void save_file(TextEditor* editor, char* file_name)
{
    if (editor == NULL || file_name == NULL)
    {
        fprintf(stderr, "Error: Invalid editor or file name\n");
        return;
    }

    // check the extension
    char const* ext = strrchr(file_name, '.');

    if (ext == NULL || strcmp(ext, ".txt") != 0)
    {
        fflush(stdout);
        fprintf(stderr, "File extension should be .txt\n");
        return;
    }

    FILE* fp = fopen(file_name, "w");

    if (fp == NULL)
    {
        fprintf(stderr, "Error: Opening the file\n");
        return;
    }

    int line_count = 0, char_count = 0;

    Node* temp = editor->head;

    while (temp != NULL)
    {
        // strcpy(buf, temp->data);
        if (fprintf(fp, "%s\n", temp->data) < 0)
        {
            fprintf(stderr, "Error: Writing to the file\n");
            fclose(fp);
            return;
        }
        char_count += strlen(temp->data);
        line_count++;

        temp = temp->next;
    }

    fclose(fp);

    printf("✅ File saved successfully as '%s'\n", file_name);
    printf("💾 Saved %d lines, %d characters.\n", line_count, char_count);
}

// close the file
void close_file(TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo)
{
    if (editor == NULL)
    {
        fprintf(stderr, "❌ Error: Invalid editor.\n");
        return;
    }

    if (file_open_flag == 0)
    {
        fprintf(stderr, "❌ Error: No file is open.\n");
        return;
    }

    free_editor(editor);
    editor->cursor     = NULL;
    editor->cursorLine = 1;
    editor->cursorPos  = 0;

    if (undo != NULL)
    {
        stack_clear(undo);
    }
    if (redo != NULL)
    {
        stack_clear(redo);
    }

    file_open_flag = 0;

    printf("✅ File closed successfully.\n");
}
