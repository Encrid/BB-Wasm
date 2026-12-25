# .toolchain/tools/paths.py

`paths.py` refuses a path of a machine in the files of the project.
Such a path names a folder of one machine, so it tells a reader nothing, and it can tell what a public project must not.

```sh
python .toolchain/tools/paths.py [--root <folder>]
```

## Functions

| Function | What it does |
| --- | --- |
| `listed_texts(value)` | Tells if a value is a list of 1 text or more. |
| `whole(text)` | Tells if a text is a whole path of a machine: a match of `MACHINE` at its start, and then a name. |
| `exceptions(root)` | Gives `[[paths.exception]]`, and stops for each fault of *Exceptions*. |
| `key_lines(text, key)` | Gives the numbers of the lines of a key of a TOML text, such as `engine.path`. They are the line of the key and each line of its value. A bracket in a quoted text or a comment does not count. |
| `matched(path, pattern)` | Tells if a path matches a pattern of an exception, 1 folder at a time, so that `*` does not cross a `/`. |
| `excused(path, text, at, listed)` | Tells if an exception excuses the match at `at` of the text of a file, and marks the pattern and the text as used. |
| `machine(path, data, listed)` | Gives each fault of a file. |
| `main()` | Runs the check. |

## The check

`paths.py` reads each file that `ours` gives with the cases, and leaves out a file with the byte 0.
A name is a letter, a digit, `.`, `_`, `~` or `-`. A fault is one of these:

- a drive letter and a colon, then a slash and a name;
- a drive letter and a colon, then 1, 2 or 4 backslashes and 2 names. A string of code writes 2 backslashes, and a string in a string 4;
- the folder `home`, `Users` or `root` at the root, `/var/folders/`, or `/mnt/` and a drive letter, then a name;
- a drive of Git Bash: a letter at the root, then `Users`, `Windows`, `Program Files`, `Work` or `Projects`;
- a share of the network: 2 or 4 backslashes, then `wsl$` or `wsl.localhost`. Else, the name of a server, a backslash and 2 names.
  The name of a server starts with a letter and has 2 characters or more.

A letter, a digit or an underscore before the drive letter makes no fault, so a web address is not a path.
A percent sign before it makes no fault either, so a format such as `%d` before a colon is not a path.
`-I` and `-L` before it make a fault, as the flags of a compiler name a folder.
A backslash escape after a colon, such as `A:\n` or `(?i:\w+)`, is no path, as 2 names do not follow it.
`#`, `]` or `:` before a root makes no fault, so a part of a web address such as `#/home/` is not a path.
A path in the project, such as `docs/extern`, is not a fault.

## Exceptions

A file that must hold such a path, for example a case of a made-up path, has an exception in `[[paths.exception]]`: `.toolchain/docs/project.toml.md`, *[[paths.exception]]*.
An exception names its files in `paths`, and then either `texts` or `keys`, never both.
With `texts`, it excuses a path of a machine that starts one of those texts, such as a made-up path of a case.
With `keys`, it excuses each path of a machine on the lines of those keys of a TOML file. Such a key is a setting of each machine.
Each other path in the same file is still a fault.

Each pattern of `paths` and each text or key must meet. A file of the pattern holds the text, or a path on the lines of the key.
Else it is a fault, so an exception cannot outlive its case.

`paths.py` stops for each of these faults of an exception:

- `[[paths.exception]]: each exception states a list of paths, a list of texts or of keys, and why`: a key is missing, `texts` and `keys` are both there, or a list is not a list of texts.
- `[[paths.exception]] <paths>: the key <key> is no key of a table: <table>.<key>`: a key has no table.
- `[[paths.exception]] <paths>: the text <text> is no whole path of a machine: a drive or a root, a separator and a name`: a short text would excuse each path.

## Output

The output follows `.toolchain/docs/shared.py.md`, *The report of a check*.

| Fault | Line |
| --- | --- |
| A file holds a path of a machine. | `<file>:<line>: a path of a machine: <start of the path>` |
| No file of a pattern of an exception holds a text of it. | `[[paths.exception]] <pattern>: the text <text> excuses nothing` |
| No file of a pattern of an exception has a path on the lines of a key of it. | `[[paths.exception]] <pattern>: the key <key> excuses nothing` |
