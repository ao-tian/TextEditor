#include <stdio.h>
#include <stdlib.h>
#include "editor.h"
#include "terminal.h"
#include "config.h"

extern EditorState E;

int main(int argc, char *argv[]) {
    enableRawMode();
    initEditor(&E);

    if (argc >= 2) {
        editorOpen(&E, argv[1]);
    }

    if (argc > 2) {
        for (int i = 2; i < argc; i++) {
            editorNewTab(&E);
            editorOpen(&E, argv[i]);
        }
    }

    editorSetStatusMessage(&E, "HELP: Ctrl-S = save | Ctrl-Q = quit | Ctrl-F = find | Ctrl-Z = undo | Ctrl-Y = redo | Ctrl-T = next tab | Ctrl-N = new tab");

    while (1) {
        editorRefreshScreen(&E);
        int c = editorReadKey();
        editorProcessKeypress(&E, c);
    }

    return 0;
}

