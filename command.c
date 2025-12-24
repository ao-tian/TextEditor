#include <stdlib.h>
#include <string.h>
#include "command.h"
#include "editor.h"

/* After including editor.h, EditorState is available as a typedef */

CommandHistory* history_new(void) {
    CommandHistory *hist = malloc(sizeof(CommandHistory));
    if (!hist) return NULL;
    
    hist->undo_stack = NULL;
    hist->redo_stack = NULL;
    hist->undo_count = 0;
    hist->redo_count = 0;
    
    return hist;
}

void history_free(CommandHistory *hist) {
    if (!hist) return;
    
    Command *cmd;
    while ((cmd = hist->undo_stack)) {
        hist->undo_stack = cmd->next;
        command_free(cmd);
    }
    while ((cmd = hist->redo_stack)) {
        hist->redo_stack = cmd->next;
        command_free(cmd);
    }
    
    free(hist);
}

void history_push_undo(CommandHistory *hist, Command *cmd) {
    if (!hist || !cmd) return;
    
    cmd->next = hist->undo_stack;
    hist->undo_stack = cmd;
    hist->undo_count++;
}

Command* history_pop_undo(CommandHistory *hist) {
    if (!hist || !hist->undo_stack) return NULL;
    
    Command *cmd = hist->undo_stack;
    hist->undo_stack = cmd->next;
    cmd->next = NULL;
    hist->undo_count--;
    
    return cmd;
}

void history_push_redo(CommandHistory *hist, Command *cmd) {
    if (!hist || !cmd) return;
    
    cmd->next = hist->redo_stack;
    hist->redo_stack = cmd;
    hist->redo_count++;
}

Command* history_pop_redo(CommandHistory *hist) {
    if (!hist || !hist->redo_stack) return NULL;
    
    Command *cmd = hist->redo_stack;
    hist->redo_stack = cmd->next;
    cmd->next = NULL;
    hist->redo_count--;
    
    return cmd;
}

void history_clear_redo(CommandHistory *hist) {
    if (!hist) return;
    
    Command *cmd;
    while ((cmd = hist->redo_stack)) {
        hist->redo_stack = cmd->next;
        command_free(cmd);
    }
    hist->redo_count = 0;
}

Command* command_new(CommandType type, int cx, int cy) {
    Command *cmd = malloc(sizeof(Command));
    if (!cmd) return NULL;
    
    cmd->type = type;
    cmd->cx = cx;
    cmd->cy = cy;
    cmd->data = 0;
    cmd->str = NULL;
    cmd->str_len = 0;
    cmd->next = NULL;
    
    return cmd;
}

void command_free(Command *cmd) {
    if (!cmd) return;
    
    if (cmd->str) {
        free(cmd->str);
    }
    free(cmd);
}

void command_execute(struct EditorState *E, Command *cmd) {
    if (!E || !cmd) return;
    
    EditorState *editor = (EditorState*)E;
    Document *doc = &editor->docs[editor->curdoc];
    doc->cx = cmd->cx;
    doc->cy = cmd->cy;
    
    switch (cmd->type) {
        case CMD_INSERT_CHAR:
            editorInsertChar(editor, cmd->data);
            break;
        case CMD_DELETE_CHAR:
            editorDelChar(editor);
            break;
        case CMD_INSERT_NEWLINE:
            editorInsertNewline(editor);
            break;
        case CMD_INSERT_STRING:
            if (cmd->str) {
                for (size_t i = 0; i < cmd->str_len; i++) {
                    editorInsertChar(editor, cmd->str[i]);
                }
            }
            break;
        default:
            break;
    }
}

void command_undo(struct EditorState *E, Command *cmd) {
    if (!E || !cmd) return;
    
    /* Cast to EditorState after including editor.h */
    EditorState *editor = (EditorState*)E;
    Document *doc = &editor->docs[editor->curdoc];
    
    switch (cmd->type) {
        case CMD_INSERT_CHAR:
            doc->cx = cmd->cx;
            doc->cy = cmd->cy;
            editorDelChar(editor);
            break;
        case CMD_DELETE_CHAR:
            doc->cx = cmd->cx;
            doc->cy = cmd->cy;
            editorInsertChar(editor, cmd->data);
            break;
        case CMD_INSERT_NEWLINE:
            doc->cx = cmd->cx;
            doc->cy = cmd->cy;
            editorDelChar(editor);
            break;
        default:
            break;
    }
}

