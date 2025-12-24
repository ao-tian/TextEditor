#ifndef COMMAND_H
#define COMMAND_H

/* Forward declaration */
struct EditorState;

/* Command pattern for undo/redo */
typedef enum {
    CMD_INSERT_CHAR,
    CMD_DELETE_CHAR,
    CMD_INSERT_NEWLINE,
    CMD_DELETE_NEWLINE,
    CMD_INSERT_STRING
} CommandType;

typedef struct Command {
    CommandType type;
    int cx, cy;              /* Cursor position when command executed */
    char data;               /* For single char operations */
    char *str;               /* For string operations */
    size_t str_len;
    struct Command *next;
} Command;

typedef struct {
    Command *undo_stack;
    Command *redo_stack;
    size_t undo_count;
    size_t redo_count;
} CommandHistory;

CommandHistory* history_new(void);
void history_free(CommandHistory *hist);
void history_push_undo(CommandHistory *hist, Command *cmd);
Command* history_pop_undo(CommandHistory *hist);
void history_push_redo(CommandHistory *hist, Command *cmd);
Command* history_pop_redo(CommandHistory *hist);
void history_clear_redo(CommandHistory *hist);

Command* command_new(CommandType type, int cx, int cy);
void command_free(Command *cmd);
void command_execute(struct EditorState *E, Command *cmd);
void command_undo(struct EditorState *E, Command *cmd);

#endif

