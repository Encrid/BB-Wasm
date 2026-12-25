# project.py

`project.py` runs the toolchain of the project.
Each command runs one tool of the folder `.toolchain/tools`.
The tools read their values from `.toolchain/toolchain.toml` and from `.toolchain/project.toml`.
`.toolchain/docs/project.toml.md` describes these values.
Do not change `project.py` or the files of `.toolchain`.

## Requirements

- Python 3.11 or a later version.
- zig at the version of `[zig] version` in `.toolchain/toolchain.toml`. The command `fetch` downloads this zig.

The tools use the zig in `../zig/<version>`, beside the folder of `project.py`, first.
It lies outside the project: zig names the files of its own folder by the working folder when that folder holds them.
Thus a build run from another folder, as a test case does, would compile the C runtime of the target again.
If that zig is not there, the tools use the zig on the path.
The tools stop if the version of zig is not the pinned version.

## Commands

```sh
python project.py <command> [<option> ...]
```

| Command | Tool | Result |
| --- | --- | --- |
| `fetch` | `.toolchain/tools/fetch.py` | Downloads zig if zig is not there. Then fetches the sources and takes the dependencies. |
| `build` | `.toolchain/tools/build.py` | Takes the dependencies and builds all the artifacts. |
| `pack` | `.toolchain/tools/build.py --pack` | Builds all the artifacts. Then puts the package into a zip file. |
| `join` | `.toolchain/tools/build.py --join` | Joins the zips of all the targets of a part into one zip. It builds nothing. |
| `test` | `.toolchain/tools/test.py` | Builds all the artifacts. Then runs all the cases. |
| `check` | `.toolchain/tools/check.py` | Runs all the checks of the project. |
| `clean` | `.toolchain/tools/clean.py` | Removes what the build made, but keeps zig and the sources that `fetch` downloaded. |
| `distclean` | `.toolchain/tools/clean.py --all` | Removes the output folder, also the sources that `fetch` downloaded. |
| `cla` | `.toolchain/tools/cla.py` | Checks that the author of a pull request signed `cla.md`. |

`project.py` gives its options to the tool without a change.
It ends with the exit status of the tool.
You can also run a tool alone, for example `python .toolchain/tools/build.py --debug`.
If the command is not in the table, `project.py` stops with the message
`project.py: name a command: fetch build pack join test check clean distclean cla`.

## The environment of the tools

`project.py` gives each tool the environment of the machine with 5 changes. So no build and no case writes to a folder of the user:

- `ZIG_GLOBAL_CACHE_DIR` and `ZIG_LOCAL_CACHE_DIR` are `global` and `local` in `[build] cache` of `.toolchain/toolchain.toml`, unless the settings of the machine give the global cache;
- `TMP`, `TEMP` and `TMPDIR` are `tmp` in `[build] folder`, in the folder of `project.py`.

Each child of a tool gets them too, such as zig and the commands of the cases.

`shared.py` sets the same 5 variables when a tool imports it: `.toolchain/docs/shared.py.md`. Thus a tool that runs alone keeps out of the folders of the user too.

`clean` and `distclean` keep the environment of the machine, as they remove the folder `build`.
They do not remove a global cache of zig outside the tree.
`fetch` puts zig in `../zig/<version>` beside the clone. So the shared toolchain is in a folder that the user chose, not in a folder of the user.
The case `tests/build/child_env.py` proves it with the grandchildren of zig and of Python. Its false rows keep the folders of the user.

## The settings of one machine

`toolchain.local.toml` in `.toolchain/config` holds the settings of one machine.
The line `/.toolchain/config/*.local.toml` of `.gitignore` makes git ignore it. It covers the folder `.toolchain/config` only, not its subfolders.
`layout.py` refuses a tracked file whose name ends with `.local.toml`, in each folder.
With no git, the walk of `ours` in `shared.py` leaves it out too.

It holds one key: `zig_global_cache` of `[build]`, the whole path of the folder of the global cache of zig.
A relative path is refused, so that the folder does not depend on the tree or on the folder of the command.

The home folder itself is refused. Each cache folder of the user is refused, with each folder in it.
Thus the setting cannot bring back the cache of the user.
The cache folders are `LOCALAPPDATA` (else `AppData/Local` of the home folder), `XDG_CACHE_HOME` (else `.cache` of the home folder) and `Library/Caches` of the home folder.
A project and its cache can be in the home folder, out of these folders.
On Windows and macOS, `shared.py` compares the paths without case, as the usual file system of these systems ignores case.

A folder outside the project is the purpose of the key, so it is allowed.
`build.py` makes the folder when a build needs it. `check` and `layout` do not make it.
`project.py` and the tools read the file with that same function. So they take and refuse the same values.

```toml
[build]
zig_global_cache = "/opt/zig-cache"
```

With the key, the worktrees and clones of a machine share 1 global cache of zig. So each tree does not build the same files again.

zig locks each manifest of its cache while it writes it. So 2 trees, or 2 runs at the same time, can use 1 cache safely.
The locks of mc23t do not cover this: they are in the git folder of 1 clone, and 2 clones have 2 such folders.
The cache only grows. To clear it, remove the folder while no build runs. The next build fills it again.

The local cache of zig stays in the tree. With no file, the global cache is in the tree too.
The configuration of the project does not read a file of `.toolchain/config` whose name ends with `.local.toml`.

A tool stops with one of these messages, after the path of the file from the root:

- `is no TOML: <error>. Write a path of Windows in '...', or with forward slashes`: a backslash in `"..."` starts an escape of TOML;
- `holds only [build] zig_global_cache`;
- `: zig_global_cache is a text, the path of a folder`;
- `: zig_global_cache is empty: write the path of a folder, or remove the key`;
- `: zig_global_cache is <path>, a relative path: write the absolute path of a folder`;
- `: zig_global_cache names <path>, which is the home folder or in a cache folder of the user: write a folder outside them`;
- `: zig_global_cache names <path>, which is a file and not a folder`;
- `: zig_global_cache names <path>, and the folder cannot be made: <error>`, from `build.py`.

When Python cannot find the home folder, a tool stops with no path of a file: `the home folder of the user is not known (<error>): set HOME, or USERPROFILE on Windows`.

The case `tests/build/child_env.py` proves it through `project.py`, through a tool alone, through `prepared` of `build.py`, and through `compile_one.py` where the project has it. Its rows also prove each refusal, the line of `.gitignore` and the walk with no git. Each false row cuts what it proves.

## Options

| Option | Result |
| --- | --- |
| `--root <folder>` | Uses the project in this folder. The default is the folder of `project.py`. |
| `--target <target>` | Builds for this target. The default is the target of this machine. |
| `--part <part>` | Acts on this part only: *Parts*. You can use this option more than one time. It is an option of `build`, `pack`, `test` and `join`. |
| `--group <group>` | Runs only this case group. You can use this option more than one time. It is an option of `test`. |
| `--tag <tag>` | Takes the part from the tag of a release: a tag `<part>-v<major>.<minor>.<patch>` gives `--part <part>`, and a tag `v<major>.<minor>.<patch>` gives no part. |
| `--debug` | Replaces each variable that `[debug]` names with the value of `[debug]`. |
| `--out <folder>` | Puts the output into this folder. The default is the folder `build` of the project. |
| `--set <name>=<value>` | Sets a key of `[variables]` to the value. You can use this option more than one time. |
| `--leave <name>` | Leaves the file `<name>` out of the deliverable and out of its zip: `.toolchain/docs/build.py.md`, *The deliverable*. It is an option of `build` and `pack`. |
| `--pack` | Puts the package into a zip file. The command `pack` gives this option to `.toolchain/tools/build.py`. |
| `--join` | Joins the zips of the targets. The command `join` gives this option to `.toolchain/tools/build.py`. |
| `--break` | Runs the false variant of each case. It is an option of `test` only. |
| `-k <text>` | Runs only the cases whose name contains `<text>`. It is an option of `test` only. |
| `--copies <number>` | Runs this number of copies of each case at the same time. It is an option of `test` only. |
| `--rounds <number>` | Runs all the cases this number of times. It is an option of `test` only. |
| `--toolchain` | Runs the cases of the toolchain, in place of the cases of the project. Only the repository `mc23t` has them. It is an option of `test` only. |
| `--branches` | Builds the project with probes, runs each case one time, and writes each branch that no case reaches. It is an option of `test` only. |
| `--leaks` | Builds the project with counts, runs each case one time, and writes each case that keeps a resource. It is an option of `test` only. |
| `--all` | Removes all of the output folder. The command `distclean` gives this option to `.toolchain/tools/clean.py`. |
| `--commits <range>` | Checks the messages of the commits of this range of git. It is an option of `check` only. |

The command `fetch` always uses the target of this machine.
The command `test` runs only on a machine of the target.
With `--root`, the tools of one project can work on a different project, for example a project in `tests`.
The local cache of zig stays in the folder of `project.py`, and zig stays beside it.
The global cache stays there too, unless the settings of one machine name its folder.

## Parts

A project can have parts: `.toolchain/docs/project.toml.md`, *[parts]*.
With `--part <part>`, each command acts on that part:

| Command | With `--part <part>` |
| --- | --- |
| `build` | Builds the artifacts of the part, and of each part that the part needs through `uses`. |
| `pack` | Builds as `build` does. Then it writes the zip of the part, and runs the package proof of the part. |
| `test` | Builds as `build` does, also the test artifacts. Then it runs only the groups of `tests/cases/<folder>`, with the folder of the part: `.toolchain/docs/project.toml.md`, *[parts]*. |
| `join` | Joins `<build>/<name>-<target>.zip` of each target into `<build>/<name>.zip`, with a folder for each target. |

With `--branches`, with `--leaks`, and for the cases that state `fail`, `test` changes only the sources of the named parts.
A part that they use is built from its own sources.
`--branches` and `--leaks` then read only the exemptions that match the files and the cases of the run.

With no `--part`, `build` and `test` act on all the parts, and `pack` writes the zip of each part. `join` joins nothing.
With or without `--part`, each build makes the artifacts of a part after the artifacts of the parts of its `uses`.
The workflow `release.yml` gives `--tag` in place of `--part`: `.toolchain/docs/workflows.py.md`, *The release*.

## Output

- The output folder is the variable `build`: `.toolchain/docs/shared.py.md`, *Variables*. Here, its name is `<build>`.
- The output folder of a target is `<build>/<target>`. With `--debug`, it is `<build>/<target>-debug`.
- An artifact is in the output folder of the target, or in its `folder` in that output folder.
- The steps of a kind put their temporary files into `<build>/<target>/obj`.
- `<build>/<target>/package.txt` lists the artifacts and the `beside` files, with the SHA-256 digest of each file.
  A different project can take these files as a dependency.
- `pack` writes one zip file, `<build>/<project>-<target>.zip`. `<project>` is the value of `[project] name`.
  In a project with parts, `pack` writes `<build>/<name>-<target>.zip` for each part, where `<name>` is the name of the part.
- `join` writes `<build>/<name>.zip` for each part of `--part`, with a folder for each target.
- Each case runs in its own empty folder, `<build>/<target>/cases/<group>/<number>`.
- `test` writes the output of the commands of all the cases into `<build>/<target>/said.txt`, but not with `--break`.
- `test --branches` puts the sources with the probes into `<build>/branches/tree`, through `<build>/branches/tree.new`, and its build, its cases and the
  file of the hits `hits.bin` into `<build>/branches/<target>`.
- `test --leaks` puts the sources with the counts into `<build>/leaks/tree`, through `<build>/leaks/tree.new`, and its build and its cases into
  `<build>/leaks/<target>`. The lines of a case are in `<build>/leaks/<target>/cases/<group>/<number>.leaks`.
- For the cases that state `fail`, `test` puts the sources with the layers into `<build>/fail/tree`, through `<build>/fail/tree.new`, and their build and
  these cases into `<build>/fail/<target>`.
- The caches of zig are in `build/zig-cache` of the folder of `project.py`. The settings of one machine can move the global cache to a folder that the trees of the machine share. A build never uses the cache of the user.

`build` writes the path of each artifact.
`pack` also writes what `packed` writes: `.toolchain/docs/build.py.md`, *The zip*.

### The zip

`pack` puts into the zip the files that `.toolchain/docs/build.py.md`, *The zip*, lists.

## Cases

`docs/contributing/tests.md` tells how to write the cases that `test` runs.

## The tests of the toolchain

The cases of the toolchain are only in the repository `mc23t`, in `.toolchain/tests/cases`. The files that they read are in `.toolchain/tests/data`.
`.toolchain/tests/docs` describes each group.
Run them in that repository after each change of the toolchain:

```sh
python project.py test --toolchain
python project.py test --toolchain --break
```

With `--toolchain`, `test` does not build the project, and does not check the messages of the code.
