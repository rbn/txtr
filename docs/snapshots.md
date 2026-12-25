# Snapshot & Undo/Redo Visual Guide

This document illustrates how `snapshots[]`, `nsnaps`, and `snap_index` work together in `src/buffer.c`.

For illustration, imagine `MAXSNAP = 4` (a 4-slot array).

---

## 1. Initial State (Empty)

Before any snapshot is taken:

```text
snapshots:  [  empty  |  empty  |  empty  |  empty  ]
                 0         1         2         3

nsnaps     = 0
snap_index = 0   (not pointing to a valid snapshot yet because nsnaps == 0)
```

---

## 2. Taking Snapshots (Array Growing)

### First snapshot (`snapshot()` called)

- `nsnaps == 0`, so `index = 0`.
- `capture_snapshot()` saves state `S0` at `snapshots[0]`.

```text
snapshots:  [   S0    |  empty  |  empty  |  empty  ]
                 ^
             snap_index (0)

nsnaps = 1
```

### Second snapshot (`S1`, buffer changed)

- `memcmp` against `snapshots[0]` sees a difference.
- `index = snap_index + 1 = 1`.

```text
snapshots:  [   S0    |   S1    |  empty  |  empty  ]
                            ^
                        snap_index (1)

nsnaps = 2
```

### Duplicate / No-op snapshot

- Suppose `snapshot()` is called again without changing `lines` or `nlines` (e.g. entering insert mode right after `Esc`, or typing and backspacing everything).
- `memcmp` against `snapshots[snap_index]` matches -> **returns early**. Nothing changes.

### Filling the array (`S2`, `S3`)

```text
snapshots:  [   S0    |   S1    |   S2    |   S3    ]
                                               ^
                                           snap_index (3)

nsnaps = 4  (array is now full: MAXSNAP == 4)
```

---

## 3. Cycling When Full (`index >= MAXSNAP`)

Now you make another edit and `snapshot()` is called:

1. `index = snap_index + 1 = 4` -> `index >= MAXSNAP`!
2. `memmove` shifts `snapshots[1..3]` left by 1 slot, **evicting `S0`**.
3. `index` is clamped to `MAXSNAP - 1` (`3`).
4. `S4` is written to `snapshots[3]`.

```text
Before memmove:  [  S0  |  S1  |  S2  |  S3  ]   (index = 4 -> full!)
                    x  <-- evicted

After memmove:   [  S1  |  S2  |  S3  |  S4  ]
                                          ^
                                      snap_index (3)

nsnaps = 4
```

---

## 4. Undo & Redo (Moving `snap_index`)

Starting from `[ S1 | S2 | S3 | S4 ]` with `snap_index = 3`, `nsnaps = 4`:

### Press `u` (`undo()`)

- Guard: `nsnaps >= 2 && snap_index > 0` passes.
- `restore_snapshot(snap_index - 1)` copies `S3` back into `lines` and sets `snap_index = 2`.

```text
snapshots:  [   S1    |   S2    |   S3    |   S4    ]
                                     ^
                                 snap_index (2)

  <-- undoable: S1, S2 -->            <-- redoable: S4 -->
```

### Press `u` again

- `snap_index` moves to `1` (`S2` is restored).

```text
snapshots:  [   S1    |   S2    |   S3    |   S4    ]
                           ^
                       snap_index (1)

  <-- undoable: S1 -->     <-- redoable: S3, S4 -->
```

### Press `Ctrl+R` / Redo (`redo()`)

- Guard: `nsnaps >= 2 && snap_index + 1 < nsnaps` passes.
- `restore_snapshot(snap_index + 1)` restores `S3` and sets `snap_index = 2`.

```text
snapshots:  [   S1    |   S2    |   S3    |   S4    ]
                                     ^
                                 snap_index (2)
```

---

## 5. Branching (New Edit After Undo)

Suppose you are at `snap_index = 1` (`S2`), with `S3` and `S4` in redo history:

```text
snapshots:  [   S1    |   S2    |   S3    |   S4    ]
                           ^
                       snap_index (1)
```

Now you make a **new edit** (`S5`):

- `index = snap_index + 1 = 2`.
- `S5` overwrites `snapshots[2]`.
- `nsnaps = index + 1 = 3` (truncates `S4` from the timeline).

```text
snapshots:  [   S1    |   S2    |   S5    | (stale) ]
                                     ^
                                 snap_index (2)

nsnaps = 3   (S4 is no longer reachable)
```
