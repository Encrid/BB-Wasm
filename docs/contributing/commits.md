# Commits

- The message of a commit has 1 line: `type(scope): description`.
- The type is `feat`, `fix`, `refactor`, `chore`, `docs`, `test`, `build`, `perf`, `style`, `ci` or `revert`.
- The description is a command, with at most 20 words.
- The message has no body, no trailer and no footer.

After `python project.py fetch`, the hook `commit-msg` of git checks each message when git makes the commit, also in a worktree. Thus git refuses a bad message before a push.
The check refuses a merge commit, and the messages `fixup! ...`, `squash! ...` and `Revert "..."` of git, in the hook and in CI.

A pull request into `dev` merges by rebase. Thus each of its commits obeys these rules.
A pull request from `dev` into `main` merges with a merge commit. The line of that commit is the title of the pull request.
The settings of the repository give a merge commit the title of its pull request, and no other line.
