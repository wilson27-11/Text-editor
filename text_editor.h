#ifndef TEXT_EDITOR_H
#define TEXT_EDITOR_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "redo_undo.h"

#define SUCCESS 0
#define FAILURE -1
#define EXIT_EDITOR 1
#define MAX_SIZE 1024

typedef struct Node
{
    char*        data;
    struct Node* prev;
    struct Node* next;
} Node;

typedef struct TextEditor
{
    Node* head;        // Pointer to the first line
    Node* tail;        // Pointer to the last line
    Node* cursor;      // Pointer to the current line
    int   cursorLine;  // Line number of the cursor
    int   cursorPos;   // Column position of the cursor
} TextEditor;


// text ops

void display_menu();

int  append_line(TextEditor* editor, const char* line);

int insert_new_line(TextEditor* editor, char* text, DynamicArrayStack* undo,
                    DynamicArrayStack* redo);

int insert_text_at_cursor(TextEditor* editor, char* text, DynamicArrayStack* undo_stack,
                          DynamicArrayStack* redo_stack);

int undo_last_edit(TextEditor* editor, DynamicArrayStack* undo_stack,
                   DynamicArrayStack* redo_stack);

int redo_last_edit(TextEditor* editor, DynamicArrayStack* undo_stack,
                   DynamicArrayStack* redo_stack);

int delete_text(int del_count, TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo);

int delete_line(TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo);

int print_data(TextEditor* editor);

void free_editor(TextEditor* editor);



// file ops

void open_file(TextEditor* editor, char* file_name, DynamicArrayStack* undo,
               DynamicArrayStack* redo);

void save_file(TextEditor* editor, char* file_name);

void close_file(TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo);


// cursor navigation

void move_cursor_up(TextEditor* editor);

void move_cursor_down(TextEditor* editor);

void move_cursor_left(TextEditor* editor);

void move_cursor_right(TextEditor* editor);

void jump_to_start_of_line(TextEditor* editor);

void jump_to_end_of_line(TextEditor* editor);

void jump_to_start_of_file(TextEditor* editor);

void jump_to_end_of_file(TextEditor* editor);


// display search

void display_text(TextEditor* editor);

void show_cursor_position(TextEditor* editor);

void find_text(TextEditor* editor, char* text);

void replace_text(TextEditor* editor, char* str, DynamicArrayStack* undo, DynamicArrayStack* redo);


// clipboard

int copy_text(TextEditor* editor, int count);

int cut_text(TextEditor* editor, int count, DynamicArrayStack* undo, DynamicArrayStack* redo);

int paste_text(TextEditor* editor, DynamicArrayStack* undo, DynamicArrayStack* redo);

void free_clipboard(void);


// function

int handle_command(char* command, TextEditor* editor, DynamicArrayStack* undo_stack,
                   DynamicArrayStack* redo_stack);

void initialize_stack(DynamicArrayStack* stack, int capacity);

void initialize_editor(TextEditor* editor, DynamicArrayStack* undo_stack,
                       DynamicArrayStack* redo_stack);

#endif
