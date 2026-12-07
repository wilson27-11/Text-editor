#include "text_editor.h"

// Duplicate a string on heap, return NULL on FAILURE
static char* copy_string(const char* src)
{
    char* dest = malloc(strlen(src) + 1);

    if (dest) strcpy(dest, src);

    return dest;
}

//Double the stack capacity when it is full
static int stack_grow(DynamicArrayStack* stack)
{
    // Still has space
    if (stack->size < stack->capacity) return SUCCESS;

    // if capacity 0 make it 16 or double it
    int new_capacity = stack->capacity ? stack->capacity * 2 : 16;

    // Use a temp
    Edit_action* temp = realloc(stack->actions, (size_t)new_capacity * sizeof(Edit_action));

    if (!temp) return FAILURE;

    stack->actions = temp;
    stack->capacity = new_capacity;

    return SUCCESS;
}

// Push an action whose text is already head owned(no copy made)
int stack_push_owned(DynamicArrayStack* stack, Edit_action action)
{
    if (stack_grow(stack) == FAILURE) return FAILURE;

    stack->actions[stack->size++] = action;

    return SUCCESS;
}

// Push an action and keep its own copy of the text
int stack_push(DynamicArrayStack* stack, Edit_action action)
{
    action.text = copy_string(action.text);

    if (!action.text) return FAILURE;

    if(stack_push_owned(stack, action) == FAILURE)
    {
        // avoid leak if push fails
        free(action.text);
        return FAILURE;
    }

    return SUCCESS;
}

// pop the top action, the caller now owns action->text and must free it
int stack_pop(DynamicArrayStack* stack, Edit_action* action)
{
    if (stack->size == 0) return FAILURE;

    *action = stack->actions[--stack->size];

    return SUCCESS;
}

// free all stored text and make the stack empty
void stack_clear(DynamicArrayStack* stack)
{
    for (int i = 0; i < stack->size; i++)
    {
        free(stack->actions[i].text);
    }

    stack->size = 0;
}

void stack_free(DynamicArrayStack* stack)
{
    // free every action text
    stack_clear(stack);
    // free the array itself
    free(stack->actions);
    stack->actions  = NULL;
    stack->capacity = 0;
}

