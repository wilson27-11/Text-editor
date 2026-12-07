#include "text_editor.h"


int main(int argc, char *argv[])
{
    TextEditor editor;
    DynamicArrayStack undo_stack;
    DynamicArrayStack redo_stack;

    char command[MAX_SIZE];

    initialize_editor(&editor, &undo_stack, &redo_stack);

    // Ignore the extra inputs
    if (argc > 2)
    {
        fprintf(stderr, "Note: Only one file can be edited at a time, Ignored the extra inputs\n");
    }

    //load file if passed
    if(argc > 1)
    {
        open_file(&editor, argv[1], &undo_stack, &redo_stack);
    }

    display_menu();

    while(1)
    {
        printf("\n\nEnter command: ");
        if(fgets(command, sizeof(command), stdin) == NULL)
        {
            // handle EOF or /d
            printf("\n");
            break;
        }

        if(handle_command(command, &editor, &undo_stack, &redo_stack) == EXIT_EDITOR)
        {
            break;
        }
    }

    free_editor(&editor);
    stack_free(&undo_stack);
    stack_free(&redo_stack);
    free_clipboard();

    return 0;
}
