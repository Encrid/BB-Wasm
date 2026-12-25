# .toolchain/tools/locks.py

`locks.py` holds the locks of the uses of the machine: `.toolchain/docs/test.py.md`, *The uses*.

A lock is the file `<use>.lock` in the folder of the locks. The variable `MC23T_LOCKS` names that folder.
With no such variable, it is `mc23t-locks` in the common git folder of the clone.
Thus each worktree of 1 clone shares the locks, also when each worktree has its own temporary folder.
Outside git, it is `mc23t-locks` in the temporary folder of the run.
To share the locks between clones, set `MC23T_LOCKS` to 1 folder for each run.

`locks.py` makes the folder writable by each user, and each file of a lock readable and writable by each user.
Thus the runs of each user share the locks of 1 folder, on the systems that permit it.

The lock of a thing of 1 build folder is in that build folder. For example, the lock of a kept tree is in `<build>/trees/locks`: `.toolchain/docs/rewrite.py.md`, *The dump phase*.
Thus 2 worktrees of 1 repository never wait for the things of each other.

Only the dump slots `dumps.<n>` are of the whole machine: `machine()`. They cap the `zig cc` dump processes of the machine, which share its processors and its memory.
`shared.py` puts the temporary folder of a run in the build folder of its clone. So `machine()` does not read `TMP` or `TMPDIR`, and 2 clones share the slots.
The folder holds only the empty files of the slots.

`opened` changes the modes only in the folder of the locks and in the folder of the machine. A lock in a build folder keeps the modes of that folder, as its user made it.

A lock is a lock of the system: `msvcrt.locking` on Windows, and `fcntl.flock` on the other systems. Thus a run that ends, also by a crash, gives back each lock that it holds.
Only an answer of the system that another run holds the lock makes a run wait. Each other error of the system stops the run.

```sh
python .toolchain/tools/locks.py <folder> <seconds> <use> ...
```

The command takes the locks of the uses in the folder, and writes `held <uses>`. It gives them back when its input ends, or after the seconds. A case uses it to hold a use while another run waits.

## Functions

| Function | Result |
| --- | --- |
| `common(root)` | Gives the common git folder of the clone in `root`. A worktree names it in its file `.git`. It gives nothing outside git. |
| `folder()` | Gives the folder of the locks. |
| `took(handle)` | Takes the lock of an open file, and gives true. It gives false at once if another run holds it. It raises each other error of the system. |
| `gave(handle)` | Gives back the lock of an open file, and closes it. |
| `stated_temp()` | Gives the temporary folder that the system states, and not the one of this run. On Windows, it is `TEMP` of the user in the registry. On the other systems, it is `/tmp`. |
| `machine()` | Gives the folder of the dump slots: `mc23t-locks` in `stated_temp()`. `MC23T_MACHINE` names a different folder, so that a test keeps out of the slots of the machine. |
| `opened(name, place)` | Makes the folder and the file of a use if they are not there, and opens the file. It asks to make the file only if it is not there. Linux can refuse that flag for a file of a different user. It gives the modes for each user only in `folder()` and `machine()`. The file is in `place`, or in the folder of the locks when `place` is empty. |
| `mine(name)` | Gives the lock of a use for the threads of this run. |
| `held(names, group, place)` | Takes the lock of each use, in the order of the names, and gives them back at the end. The locks are in `place`, or in the folder of the locks when `place` is empty. For each use, it first takes the lock of `mine`, so that only 1 thread of a run waits for the file of the use. While it waits for the file, it writes the line of a wait: `.toolchain/docs/test.py.md`, *The uses*. |
| `waited(seconds)` | Adds the seconds of a wait to `WAITED`, the time that this run waited for other runs. |
| `free_one(name, count)` | Takes the first free use of `<name>.0` to `<name>.<count - 1>` in the folder of `machine`, and gives its locks, or nothing when each one is held. |
| `one_of(name, count, group)` | Takes 1 of `count` uses `<name>.<n>`, and gives it back at the end. While each one is held, it writes `<group>: waits for a use <name>, which other runs hold`, and waits. The uses are in the folder of `machine`, and not in the folder of the locks. Thus at most `count` runs or threads do the work at the same time. This includes the runs of other repositories and clones. |
| `main()` | Reads the folder, the seconds and the uses, and holds them until its input ends or the seconds pass. |
