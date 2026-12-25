# Inside txtr

This is the C editor running in WebAssembly. The browser sends keystrokes to the same editing code I use in a Linux terminal. xterm.js draws the result.

## Try moving the gap

1. Press **j** to reach the greeting, then **l** a few times. Watch the cursor move through the text.
2. Press **i** and type a letter. Look at the second row of characters below the status bar. The dots are free slots in the array. The editor moves that gap to the edit, then fills one slot.
3. Type a few more letters and press **Esc**. Press **u** to undo the whole insert session, then **r** to replay it.

This demo keeps the document small so you can see the storage and undo history at once. **S** saves a copy in memory and **R** restores it. Refreshing the page discards both.

[Explore txtr on GitHub](https://github.com/rbn/txtr)
