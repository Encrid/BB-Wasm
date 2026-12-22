# .toolchain/tools/paths.py

`paths.py` refuses a path of a machine in the files of the project.
Such a path names a folder of one machine, so it tells a reader nothing, and it can tell what a public project must not.

```sh
python .toolchain/tools/paths.py [--root <folder>]
```

## The check

`paths.py` reads each file that `ours` gives with the cases, and leaves out a file with the byte 0.
A fault is one of these:

- a drive letter and a colon, then a slash or 1 or 2 backslashes, then a letter, a digit, `.`, `_`, `~` or `-`. A string of code writes 2 backslashes;
- the folder `home` or `Users` at the root, between two slashes.

A letter, a digit or an underscore before the drive letter makes no fault, so a web address is not a path.
A percent sign before it makes no fault either, so a format such as `%d` before a colon is not a path.
A path in the project, such as `docs/extern`, is not a fault.

## Exceptions

A file that must hold such a path, for example a case of a made-up path, has an exception in `[[paths.exception]]`: `.toolchain/docs/project.toml.md`, *[[paths.exception]]*.
An exception excuses only the texts that it names, in the files that it names.
A path of a machine is excused when it starts one of those texts. Each other path in the same file is still a fault.
A text that no named file holds is a fault, so an exception cannot outlive its case.

## Output

The output follows `.toolchain/docs/shared.py.md`, *The report of a check*.

| Fault | Line |
| --- | --- |
| A file holds a path of a machine. | `<file>:<line>: a path of a machine: <start of the path>` |
| A text of an exception is in no file that it names. | `[[paths.exception]] <paths>: the text <text> excuses nothing` |
