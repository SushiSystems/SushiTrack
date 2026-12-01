# Agent instructions

Standard: sushiskills
Company layer: sushisystems

This repository holds SushiTrack, a multi-object tracker library with a C API and a Python
binding. Load `sushiskills` and `sushisystems-specific` before working here; they name the skill
each task needs and the Sushi skill loaded beside it.

Build, test and run through `st` only (`st build`, `st test`, `st run <target>`); `sushitrack` is
the same command under its full name. `docs/getting_started/INSTALL.md` has the install steps and
`docs/reference/CLI.md` every command. The library compiles as C++17 and takes no C++20 feature,
since its consumers link it across a C++17 ABI.

Check before reporting work as finished:

```
python -m sushicore.tools check .
```

<!-- agent-block:begin -->
## Backlog and design

1. Session start, when the owner gave no task: `st backlog next`. Take what it gives. A task
   from the owner comes first.
2. A defect or limitation turns up: `st backlog add issue ...` or `st backlog add work ...`
   at once.
3. Before changing a module: `st design owner <path>`, and `st backlog here <path>` for
   the open entries on it.
4. Finishing: `st backlog close <ID>` in the same commit, and the changelog line it prints.
   The commit message ends with `Backlog: <ID>`, or `Backlog: none (<reason>)`; an open entry on a
   changed file is closed or named there.
5. Once per clone: `python -m sushicore.tools install-hooks .`.

State is read with these commands. It is never read from a markdown file or the git log.

## Skills

Load `sushiskills` and `sushisystems-specific` before any work. With each doctrine skill a task
loads, load the Sushi skill that `sushisystems-specific` names beside it.
<!-- agent-block:end -->
