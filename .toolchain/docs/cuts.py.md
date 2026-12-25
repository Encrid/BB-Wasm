# .toolchain/tools/cuts.py

`cuts.py` finds the outcomes that `test --branches` leaves out because of a cut: `.toolchain/docs/branches.py.md`.

A cut is a switch that breaks one part of the code. Thus a case with a false variant shows that its claim finds the fault.
A project can compile its cuts as constants in the shipped build, and as variables in one test build that sets them at run time:

```c
#ifdef TEST_BUILD
extern bool NO_LIMIT;
#else
constexpr bool NO_LIMIT = false;
#endif
```

`--branches` runs the cases only as written, and a cut is on only in a false variant. Thus no case as written can reach an outcome that needs the cut on.

## The cuts of a project

`[branches] cuts` of `.toolchain/project.toml` names the files that declare the cuts: `.toolchain/docs/project.toml.md`.
A variable of such a file, outside each function, is a cut if both of these are true:

- each shipped build that declares it gives it the same `constexpr` value, `true` or `false`. An artifact with no `test = true` is a shipped build;
- a test build declares it as a variable that is not `constexpr`.

The name of a variable is no reason to take it as a cut. With no `cuts`, the report leaves out nothing.

## The outcomes that the report leaves out

Each cut has the value of the shipped build. An outcome is left out only if this value makes it impossible:

| Code, with `CUT` false in the shipped build | Left out |
| --- | --- |
| `if (CUT)` | The side true. The side false stays. |
| `if (ready && !CUT)` | The side false of `!CUT`. Both sides of `ready` stay. |
| `if (CUT && ready)` | The side true of `CUT`, and both sides of `ready`, since the program reads `ready` only with the cut on. |
| `if (CUT) { ... } else { ... }` | Each outcome of the first block. The `else` stays. |
| `if (!CUT) return 1; ...` | Each outcome after the `return`, in the same block. |

The same is true for `?:`, `while` and `for`. Code that a label or a `case` can enter from outside stays in the report, and so does the code that follows it.
A function that only such code calls stays in the report too.
A jump into the body of a `for` also reaches its step.

Two builds can compile the same code, and one build can include it two times. The outcome is left out only if no place can reach it.
A condition that combines a cut with a value of the run in one leaf, such as `left < need + CUT`, stays in the report.

A test build can also have a cut as `constexpr ... = true`. The report does not read that value, since only a false variant runs such a build.
If a case as written runs one, an outcome that only that build reaches is left out until the case reaches it.

The probes do not change. If a case as written reaches such an outcome, it counts as an outcome that is reached.

## Functions

| Function | Result |
| --- | --- |
| `bare(node)` | Gives the node in the parentheses and the implicit casts of `node`. |
| `constant_of(node)` | Gives the truth of a literal, or `None`. |
| `truth(sense, values)` | Gives `True`, `False`, or `None` if a value of the run decides. `sense` is what `Marks.sense` gives, and `values` holds the value of each cut. |
| `entered(node, inside)` | Tells if a jump can enter `node`: it holds a label, or a `case` of a `switch` outside it. |
| `jumps(node)` | Tells if a statement ends with `return`, `break`, `continue` or `goto`. |
| `cut_values(trees)` | Gives the value of each cut: *The cuts of a project*. |
| `left_out(trees)` | Gives the value of each cut, and the sides that are left out for each condition and label of each file. Each tree is its `Marks` and if the shipped build compiles it. |

`Marks` keeps what one syntax tree says about the cuts. `Probing` of `branches.py` holds one.

| Function of `Marks` | Result |
| --- | --- |
| `declared(node, path)` | Keeps the name and the value of a variable that a file of `cuts` declares. |
| `sense(node)` | Gives the cuts of a condition with their `!`, `&&` and `\|\|`, or `None` if it has no cut. |
| `joined(kind, inner)` | Gives the sense of the operands of 1 operator. |
| `arms(node, raw)` | Gives the condition that each child of `node` needs, if a cut is in it. |
| `after(raw)` | Gives the condition that each statement of a block needs, from each `if` before it that ends with a jump. |
| `keep(path, key, node)` | Keeps the conditions that each side of a probe needs. |
