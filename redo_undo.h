#ifndef REDO_UNDO_H
#define REDO_UNDO_H

typedef enum
{
    INSERT_TEXT,
    DELETE_TEXT,
    REPLACE_LINE,
    INSERT_LINE,
    DELETE_LINE
} Edit_type;

typedef struct
{
    Edit_type type;
    int       line_num;
    int       col_pos;
    char*     text;
    int       prev_cur_line;
    int       prev_cur_pos;
}Edit_action;

typedef struct
{
    Edit_action* actions;   // Dynamic array of actions
    int     size;           // Current size of the stack
    int     capacity;       // Current capacity of the stack
} DynamicArrayStack;

int stack_push_owned(DynamicArrayStack* stack, Edit_action action);

int stack_push(DynamicArrayStack* stack, Edit_action action);

int stack_pop(DynamicArrayStack* stack, Edit_action* action);

void stack_clear(DynamicArrayStack* stack);

void stack_free(DynamicArrayStack* stack);

#endif
