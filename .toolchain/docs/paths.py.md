# .toolchain/tools/paths.py

`paths.py` refuses a path of a machine in the files of the project.
Such a path names a folder of one machine, so it tells a reader nothing, and it can tell what a public project must not.

```sh
python .toolchain/tools/paths.py [--root <folder>]
```

## Functions

| Function | What it does |
| --- | --- |
| `whole(text)` | Tells if a text is a whole path of a machine: a match of `MACHINE` at its start, and then a name. |
| `exceptions(root)` | Gives `[[paths.exception]]`, and stops for each fault of *Exceptions*. |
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
An exception excuses only the texts that it names, in the files that it names.
A path of a machine is excused when it starts one of those texts. Each other path in the same file is still a fault.

Each pattern of `paths` and each text of `texts` must meet: a file of the pattern holds the text.
Else it is a fault, so an exception cannot outlive its case.

`paths.py` stops for each of these faults of an exception:

- `[[paths.exception]]: each exception states a list of paths, a list of texts and why`: a key is missing, or `paths` or `texts` is not a list of texts.
- `[[paths.exception]] <paths>: the text <text> is no whole path of a machine: a drive or a root, a separator and a name`: a short text would excuse each path.

## Output

The output follows `.toolchain/docs/shared.py.md`, *The report of a check*.

| Fault | Line |
| --- | --- |
| A file holds a path of a machine. | `<file>:<line>: a path of a machine: <start of the path>` |
| No file of a pattern of an exception holds a text of it. | `[[paths.exception]] <pattern>: the text <text> excuses nothing` |
