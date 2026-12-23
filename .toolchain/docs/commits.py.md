# .toolchain/tools/commits.py

`commits.py` checks the messages of the commits, as `docs/contributing/commits.md` tells.

```sh
python .toolchain/tools/commits.py [--root <folder>] [--commits <range>]
python .toolchain/tools/commits.py [--root <folder>] --message <file>
```

With `--commits <range>`, `commits.py` checks each commit that `git log <range>` gives, also each merge commit.
The workflow `ci` gives the range of the pull request.

With `--message <file>`, `commits.py` checks the message in `<file>`, before git makes the commit. The hook `commit-msg` of `fetch` gives this option: `.toolchain/docs/fetch.py.md`, *The hook*.
`message_of` reads the text that git records, as *The message of the hook* tells. The faults have no name of a commit.

Without `--commits`, `commits.py` checks the commits of the branch, when `shared.repository` gives true and the repository has a commit.
These are the commits of `git log HEAD --not <dev> <main>`: the commits that neither `dev` nor `main` holds.
`<dev>` is `origin/dev`, or else `dev`, and `<main>` is `origin/main`, or else `main`. A branch that is not there is left out.

Thus a branch from `main` does not get the faults of the merge commits that only `main` holds.
A branch from `dev` checks the same commits as before.
On `dev` or `main` with no commit of its own, it checks no commit, and it passes.
If neither `dev` nor `main` is there, `commits.py` checks only the last commit, `HEAD`.
With no repository, or a repository with no commit, it has no commit to check, and it passes. Thus a copy of the project without git passes.

## The checks

1. The message has 1 line. Thus it has no body, no trailer and no footer.
2. The line is `<type>(<scope>): <description>` or `<type>: <description>`. The scope has no space and no parenthesis.
3. The type is one of `[commits] types` of `.toolchain/toolchain.toml`.
4. The description has at most `[commits] words` words. Each group of characters between 2 spaces counts.

`commits.py` cannot check that the description is a command of STE. The reviewer of the pull request checks it.

## The message of the hook

`message_of` reads the file as git records the message:

1. It decodes the bytes with `i18n.commitEncoding`, `utf-8` by default. A byte that does not decode becomes a replacement character, so the hook shows no traceback.
2. The comment character is `core.commentChar`, `#` by default.
   With `auto`, it is the first character of `#;@!$%^&|:` that the message uses as git does.
   Such a character starts the line of the scissors, or it is a line of its own.
3. It removes the line of the scissors, `<char> ------------------------ >8 ------------------------`, and each line after it, as `git commit -v` does.
4. It removes each line that starts with the comment character.

While a cherry-pick or a revert waits for its commit, `--continue` strips the message in each mode of `commit.cleanup`.
The hook then takes the comment lines.
Else git removes these lines only when it cleans the message as `strip`. `commit.cleanup` sets the mode:

- `strip`: git removes them in each commit, so the hook takes them.
- `verbatim`, `whitespace` or `scissors`: git keeps them, so a comment line with a word is a fault: `a line that starts with # may be kept by git: remove it`.
  With `scissors`, git keeps only the lines before the line of the scissors.
- No value: git strips when it edits the message, and keeps the lines of `-m`, `-F` and `--no-edit`.

With no value, the hook reads `GIT_EDITOR`. The hook of `fetch` runs `commits.py --hook <file>`, so `commits.py` knows that git runs it.
git gives the hook `GIT_EDITOR` with the value `:` when it does not edit the message, also when the user exported another `GIT_EDITOR`.
With another value, or with no `GIT_EDITOR`, git edits the message, and the hook takes the lines.
git leaves `GIT_EDITOR` unset when the editor comes from `core.editor`, `VISUAL`, `EDITOR` or its default.

With `:`, the comment line with a word is a fault, as with `-m`. `commit --no-edit` after a merge keeps the lines, so the hook refuses them.

In a run of `--message`, as by hand, a line that holds only the comment character shows the editor.
`--hook` takes no `--commits` or `--message`: `commits.py: --hook <file> is the run of the hook commit-msg, and takes no --commits or --message`.
A `--hook` or `--message` that is empty or names no file stops: `commits.py: --hook names no file of a commit message: '<path>'`.

The hook cannot see 2 things, so CI checks the message in these cases:

- a flag `--cleanup` of the command line, because the hook reads only the configuration of git;
- a `git commit` while `CHERRY_PICK_HEAD` or `REVERT_HEAD` exists, in place of `--continue`.
  git can keep its comment lines, but the hook cannot tell it from `--continue`, and takes them.
CI checks the message that git records, so a case that the hook misses fails there.

As in CI, a merge commit, and a message of git such as `fixup! ...`, `squash! ...` or `Revert "..."`, is not `type(scope): description`, and the check refuses it.

## Output

The faults come in the order that `git log` gives, and the count names commits.
The output follows `.toolchain/docs/shared.py.md`, *The report of a check*.
`<commit>` is the short name of the commit that `git` gives.

| Fault | Line |
| --- | --- |
| The message has a second line. | `<commit>: the message has more than 1 line` |
| The line has a different form. | `<commit>: the line is not type(scope): description` |
| The type is not in the list. | `<commit>: the type <type> is not in the list` |
| The description is too long. | `<commit>: the description has <count> words, and <most> is the most` |

If `git log` fails, `commits.py` stops: `git log <range>: <error>`.

## Functions

| Function | Result |
| --- | --- |
| `faults(message, rules)` | Gives the faults of one message. `rules` is `[commits]` of the configuration. |
| `git_setting(root, name, default)` | Gives the value of a setting of git, or `default`. |
| `cleaned_by_git(root, lines, char, hooked)` | Tells if git removes the comment lines of the message: *The message of the hook*. |
| `message_of(path, root)` | Gives the message in the file of the hook `commit-msg`. It also gives a fault for a comment line that git can keep: *The message of the hook*. |
| `published(root)` | Gives the names of `dev` and `main` that exist, the remote name first. |
| `main()` | Reads the options, reads the messages with `git log` or the file of `--message`, and writes the faults. |
