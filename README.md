# txtr

txtr is a small, Vim-inspired terminal text editor written in C. I’m building it to learn how editors work from the inside, one working stage at a time. The project runs in a Linux terminal, including Ubuntu under WSL.

## What works today

- **Terminal interface.** txtr configures terminal input with `termios`, draws an editing area and status bar on the alternate screen, and restores terminal settings on exit.
- **Modal editing.** Normal and insert modes, cursor movement with `h`, `j`, `k`, and `l`, and commands to insert, delete, split, and join text.
- **Gap-buffer storage.** Each line has its own fixed-size character array and gap. The buffer owns the text and line count. The editor tracks the cursor and translates its position into terminal coordinates when drawing.
- **File I/O.** Save and load plain text. Loading validates the file in temporary storage before replacing the open document. A final newline terminates the last line, and consecutive newlines can represent blank lines.
- **Undo and redo.** History stores document and cursor snapshots. An insert-mode session groups its edits into one undo step.

The fixed line and document sizes keep the current editor small enough to inspect in a debugger. The next stages lift those limits as the editor gains features that need more room.

## Build and run

From the repository root on Linux or WSL, with a C compiler and Make installed:

```sh
make
./txtr
```

## Roadmap

Each milestone has a behavior to check before moving on.

### Stage 1 · Work with real files

| Milestone | Done when | C practice |
| --- | --- | --- |
| 1. File paths and unsaved changes | I can open a path from the command line, save to a chosen path, and get a warning when opening another file or quitting would discard edits. | Argument parsing, string ownership, and tracking whether the current revision matches the saved one. |
| 2. Safe replacement on save | I can save over an existing file, and a simulated write failure leaves the original file intact. | Temporary files, checked I/O, and cleanup on failure. |
| 3. Vertical scrolling | I can navigate beyond the visible rows and keep the cursor in view while the header and status bar stay in place. | Bounds checking and translating document coordinates to screen coordinates. |

### Stage 2 · Remove fixed storage limits

| Milestone | Done when | C practice |
| --- | --- | --- |
| 4. Grow the line array | I can load or insert more than the original line limit, and a failed allocation leaves the document usable. | Dynamic arrays, capacity growth, and safe use of `realloc`. |
| 5. Grow each line’s gap buffer | I can edit a line longer than the original limit and scroll horizontally to follow the cursor. Undo and redo still restore independent copies of the document. | Moving overlapping memory, deep copies, and freeing owned allocations. |

### Stage 3 · Make editing faster

| Milestone | Done when | C practice |
| --- | --- | --- |
| 6. Search and repeat | I can search for literal text, jump to the next or previous match, and wrap at the document boundary. | Bounded string searches and traversal across lines. |
| 7. Yank and paste lines | I can copy a line, move elsewhere, and paste it without the copy changing when I edit the original. | Ownership and lifetime of copied text, plus inserting multiple lines safely. |
| 8. Command line | I can open, save, and quit through commands such as `:e`, `:w`, and `:q`, with feedback for invalid commands. | Input handling, parsing, and dispatch. |

### Stage 4 · Measure and revise

| Milestone | Done when | C practice |
| --- | --- | --- |
| 9. Profile editing and rendering | I can replay the same workload and measure gap movement and screen redraw separately. If I change either, I can compare the results. | Timing, repeatable benchmarks, and checking the cost of memory moves and terminal writes. |
| 10. Store edits in undo history | I can undo and redo inserts, deletes, and line splits or joins using records of the changed text, while preserving insert-session grouping. | Reversible operations, variable-sized records, and memory ownership. |

The gap buffer stays in use through these stages. Measurements from larger files and longer edit sessions will help decide whether a piece table or another representation is worth trying.
