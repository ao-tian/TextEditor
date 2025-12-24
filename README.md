# TEdit - Terminal Text Editor

A terminal-based text editor built in C, featuring modular architecture, design patterns, and efficient data structures. Inspired by the [kilo editor tutorial](https://viewsourcecode.org/snaptoken/kilo/).

## Overview

TEdit is a full-featured terminal text editor that demonstrates practical application of software engineering principles in C. It implements a gap buffer data structure for efficient text operations, uses the command pattern for undo/redo functionality, and employs the strategy pattern for extensible syntax highlighting.

## Technical Highlights

### Data Structures and Algorithms

**Gap Buffer Implementation** (`buffer.c`)
- Efficient O(1) insertions and deletions at cursor position
- Amortized O(n) worst-case for gap movement, optimized with growth strategy
- Memory-efficient dynamic allocation with configurable growth factor
- Practical application: Enables fast text editing operations even on large files

**Text Rendering Algorithm** (`editor.c`)
- Tab expansion algorithm: Converts tab characters to spaces based on tab stops
- Cursor position conversion: Bidirectional mapping between character positions and rendered positions
- Viewport scrolling: Efficient screen update algorithm that only renders visible content

### System Design Patterns

**Command Pattern** (`command.c`)
- Encapsulates edit operations as command objects with execute/undo methods
- Maintains separate undo and redo stacks for history management
- Enables extensible command system for future operations
- Application: Provides robust undo/redo functionality without coupling editor logic to history management

**Strategy Pattern** (`syntax.c`)
- Pluggable syntax highlighting system with language-specific strategies
- Each language defines its own keyword sets, comment delimiters, and highlighting rules
- Easy to extend: Add new languages by implementing the SyntaxHighlight interface
- Application: Clean separation between highlighting logic and editor rendering

**Modular Architecture**
- Separation of concerns: Terminal I/O, buffer management, editor logic, and syntax highlighting are independent modules
- Clear interfaces between modules with minimal coupling
- Each module can be tested and modified independently

## Building and Installation

### Prerequisites

- C compiler (GCC or Clang)
- POSIX-compliant terminal (macOS Terminal, Linux terminal, or compatible)
- Make utility

### Build Instructions

1. Clone or download this repository
2. Navigate to the project directory:
   ```bash
   cd TextEditor
   ```

3. Compile the editor:
   ```bash
   make
   ```

4. The executable `tedit` will be created in the current directory

### Installation (Optional)

To install system-wide:
```bash
make install
```

This copies the `tedit` executable to `/usr/local/bin/` (requires sudo on most systems).

## Getting Started

### Quick Start Tutorial

**Step 1: Build the Editor**

Navigate to the project directory and compile:
```bash
cd TextEditor
make
```

This creates the `tedit` executable. If you see warnings, they can be safely ignored.

**Step 2: Open the Editor**

The editor must be run in a real terminal (Terminal.app on macOS, or any terminal emulator). It will not work in IDE integrated terminals.

Open a file:
```bash
./tedit filename.txt
```

If the file doesn't exist, it will be created when you save. To start with an empty buffer:
```bash
./tedit
```

**Step 3: Basic Editing**

Once inside the editor, you'll see a full-screen interface:
- The main area shows your file content
- The bottom bar shows keybindings (help menu)
- The status bar (above help) shows filename and line count

Try these basic operations:
1. **Type text**: Just start typing to insert text at the cursor
2. **Move cursor**: Use arrow keys to move around
3. **Delete text**: Press Backspace to delete character before cursor, or Delete to remove character at cursor
4. **Save**: Press `Ctrl-S` (hold Control, press S) - you'll see a confirmation message
5. **Quit**: Press `Ctrl-Q` to exit

**Step 4: Navigation**

- **Arrow Keys**: Move cursor one character/line at a time
- **Home**: Jump to beginning of current line
- **End**: Jump to end of current line
- **Page Up/Down**: Scroll by one screenful

**Step 5: Advanced Features**

**Undo/Redo:**
- Press `Ctrl-Z` to undo your last edit
- Press `Ctrl-Y` to redo
- You can undo multiple times to go back through your edit history

**Search:**
1. Press `Ctrl-F` to enter search mode
2. Type your search term (you'll see it in the status bar)
3. Press Enter to find the first occurrence
4. Press ESC to cancel search
5. The editor will jump to the found text and highlight it

**Multiple Files (Tabs):**
Open multiple files at once:
```bash
./tedit file1.c file2.py file3.txt
```

Then switch between them:
- `Ctrl-T`: Switch to next tab
- `Ctrl-P`: Switch to previous tab
- `Ctrl-N`: Open new empty tab
- `Ctrl-W`: Close current tab

**Step 6: Saving and Exiting**

- **Save**: `Ctrl-S` saves the current file
- **Quit**: `Ctrl-Q` exits the editor
  - If you have unsaved changes, you'll need to press `Ctrl-Q` three times to confirm
  - Or save first with `Ctrl-S`, then `Ctrl-Q` once

### Complete Keybindings Reference

**Navigation**
- Arrow Keys: Move cursor
- Home/End: Jump to start/end of line
- Page Up/Down: Scroll by page

**Editing**
- Type: Insert text at cursor
- Backspace/Delete: Delete character
- Enter: Insert newline
- Ctrl-S: Save file
- Ctrl-Z: Undo
- Ctrl-Y: Redo

**Search**
- Ctrl-F: Search (type query, press Enter to find, ESC to cancel)

**Tabs (Multi-file editing)**
- Ctrl-T: Switch to next tab
- Ctrl-P: Switch to previous tab
- Ctrl-N: Open new empty tab
- Ctrl-W: Close current tab

**Exit**
- Ctrl-Q: Quit (press 3 times if file has unsaved changes)

### Configuration

Create `~/.teditrc` in your home directory to customize settings:
```
tab_stop=4
show_line_numbers=0
tab_width=4
theme=default
```

The editor will automatically load these settings on startup.

### Example Session

Here's a complete example of using the editor:

```bash
# 1. Create a test file
echo "Hello World" > test.txt

# 2. Open it in the editor
./tedit test.txt

# 3. In the editor:
#    - Use arrow keys to move to end of line
#    - Type " - Welcome to TEdit!"
#    - Press Ctrl-S to save
#    - Press Ctrl-Q to quit

# 4. Verify your changes
cat test.txt
# Output: Hello World - Welcome to TEdit!
```

### Troubleshooting

**"Operation not supported by device" error:**
- You're not in a real terminal. Run the editor from Terminal.app (macOS) or a terminal emulator, not from an IDE's integrated terminal.

**Editor looks strange or garbled:**
- Make sure your terminal window is large enough (at least 80x24 characters)
- Try resizing your terminal window
- The editor requires a terminal that supports ANSI escape sequences

**Can't quit the editor:**
- If you have unsaved changes, press `Ctrl-Q` three times
- Or save first with `Ctrl-S`, then press `Ctrl-Q` once

**Syntax highlighting not working:**
- Syntax highlighting is automatically enabled for `.c`, `.h`, and `.py` files
- Other file types will display without highlighting
- You can extend support by modifying `syntax.c`

## Architecture

### Module Structure

```
terminal.c/h    - Terminal control, raw mode, key input handling
buffer.c/h      - Gap buffer data structure implementation
editor.c/h      - Core editor logic, cursor management, file I/O
command.c/h     - Command pattern for undo/redo system
syntax.c/h      - Syntax highlighting with strategy pattern
config.c/h      - Configuration file parsing
main.c          - Entry point and main event loop
```

### Design Decisions

**Gap Buffer vs. Line Array**
- Traditional approach: Store text as array of lines, O(n) insertion/deletion
- Gap Buffer: Maintains gap at cursor, O(1) operations at cursor position
- Trade-off: Slightly more complex implementation for significantly better performance on large files

**Command Pattern for Undo/Redo**
- Alternative: Store entire file state snapshots (memory intensive)
- Command Pattern: Store only operations, reconstruct state by replaying (memory efficient)
- Enables unlimited undo history with minimal memory overhead

**Modular vs. Monolithic**
- Single-file approach (like original kilo): Simpler but harder to maintain
- Modular approach: Clear separation, easier testing, better for larger projects
- Demonstrates real-world software architecture principles

## Tutorial: Building from Scratch

This section provides a step-by-step guide for understanding and building a similar editor. For the original kilo tutorial, see the [official guide](https://viewsourcecode.org/snaptoken/kilo/).

### Step 1: Terminal Setup

**Objective**: Enable raw mode for direct terminal control

**Key Concepts**:
- Terminal modes: Canonical (line-buffered) vs. Raw (character-by-character)
- POSIX terminal interface: `termios` structure and `tcgetattr`/`tcsetattr`

**Implementation** (`terminal.c`):
```c
void enableRawMode(void) {
    struct termios raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}
```

**Why**: Raw mode allows reading individual keystrokes without waiting for Enter, essential for interactive editors.

### Step 2: Gap Buffer Data Structure

**Objective**: Implement efficient text storage

**Key Concepts**:
- Gap buffer: Array with a "gap" of unused space at cursor position
- Insertion: Fill gap, move gap forward
- Deletion: Expand gap backward
- Gap movement: When cursor moves, relocate gap

**Implementation** (`buffer.c`):
```c
typedef struct {
    char *data;
    size_t size;
    size_t gap_start;
    size_t gap_end;
    size_t length;
} GapBuffer;
```

**Algorithm Complexity**:
- Insert at cursor: O(1) amortized
- Delete at cursor: O(1) amortized
- Move cursor: O(n) worst-case, but optimized with gap growth strategy

**Why**: Provides constant-time operations at cursor position, which is where most editing happens.

### Step 3: Command Pattern for Undo/Redo

**Objective**: Implement undo/redo without storing full file snapshots

**Key Concepts**:
- Command Pattern: Encapsulate operations as objects
- Each command knows how to execute and undo itself
- Maintain two stacks: undo (past operations) and redo (undone operations)

**Implementation** (`command.c`):
```c
typedef struct Command {
    CommandType type;
    int cx, cy;
    char data;
    struct Command *next;
} Command;

void history_push_undo(CommandHistory *hist, Command *cmd);
Command* history_pop_undo(CommandHistory *hist);
```

**Algorithm**:
1. On edit: Create command, push to undo stack, clear redo stack
2. On undo: Pop from undo stack, execute undo, push to redo stack
3. On redo: Pop from redo stack, execute command, push to undo stack

**Why**: Memory efficient - stores operations, not states. Enables unlimited undo with minimal memory.

### Step 4: Strategy Pattern for Syntax Highlighting

**Objective**: Extensible syntax highlighting system

**Key Concepts**:
- Strategy Pattern: Define family of algorithms, make them interchangeable
- Each language is a strategy with its own highlighting rules
- Editor uses strategy interface, doesn't know language details

**Implementation** (`syntax.c`):
```c
typedef struct {
    char **keywords;
    char *singleline_comment_start;
    int flags;
} SyntaxHighlight;

SyntaxHighlight* syntax_get_highlight(const char *filename);
```

**Algorithm**:
1. Detect language from file extension
2. Select appropriate highlighting strategy
3. Apply highlighting rules (keywords, strings, comments, numbers)
4. Render with color codes

**Why**: Easy to add new languages without modifying core editor code. Demonstrates open/closed principle.

### Step 5: Editor Core Logic

**Objective**: Coordinate all components into working editor

**Key Concepts**:
- Event loop: Read input, process, update display
- State management: Cursor position, viewport, file content
- Rendering: Convert internal state to terminal output

**Implementation** (`editor.c`):
- Maintains document state (rows, cursor, viewport)
- Processes keyboard input
- Updates screen using escape sequences
- Handles file I/O

**Algorithm Flow**:
```
1. Initialize editor state
2. Load file (if provided)
3. Enter event loop:
   a. Read keypress
   b. Process command
   c. Update state
   d. Refresh screen
4. Cleanup on exit
```

## Learning Outcomes

By studying this codebase, you will understand:

1. **Data Structures**: Gap buffer implementation, its trade-offs, and when to use it
2. **Design Patterns**: Command pattern for history, Strategy pattern for extensibility
3. **System Programming**: POSIX terminal control, file I/O, memory management
4. **Software Architecture**: Modular design, separation of concerns, interface design
5. **Algorithms**: Text rendering, cursor position calculation, viewport management

## References

- [Kilo Editor Tutorial](https://viewsourcecode.org/snaptoken/kilo/) - Original tutorial that inspired this project
- [Gap Buffer](https://en.wikipedia.org/wiki/Gap_buffer) - Data structure documentation
- [Command Pattern](https://en.wikipedia.org/wiki/Command_pattern) - Design pattern reference
- [Strategy Pattern](https://en.wikipedia.org/wiki/Strategy_pattern) - Design pattern reference

## License

This project is for educational purposes, demonstrating software engineering principles in C.
