# CLI

**Status:** Shipped — 2026-12-16
**About:** st answers to the verbs, help panels and flags that every Sushi CLI shares.
**Modules:** `cli`

## Problem

sushicore defines one command surface for every Sushi CLI: the same verbs, under the same help
panels, with the same flags, so that a person who knows `se build` knows `sd build`. `st` grew its
own. Its help page has three panels of its own naming, `build` and `run` declare their flags by
hand, `run` cannot choose a build type, there is no `check` or `bench`, and two verbs that exist
elsewhere have private names here (`deploy` for `package`, `paths` for `where`). All of it is
declared in one 400-line `cli.py`, so adding a command means editing the file every other command
lives in.

## Solution

The owner's ruling: `st` is shaped like the other Sushi CLIs, divided logically, and identical to
them as far as possible, so that someone who knows how to use SushiEngine knows how to use
SushiTrack.

The source follows sushiengine's layout: one module per command under `commands/`, which only
parses and delegates, and the work under `services/`. The surface follows sushicore's
`docs/guides/COMMAND_LINE_INTERFACE.md`, and is taken from sushicore wherever sushicore offers the
declaration, so a flag that changes there changes here with no edit.

A word that is renamed keeps running, hidden, through sushicore's alias table, so no script or CI
job breaks on the day of the change.

## Literature review

None.

## Design

| Panel | Commands |
| --- | --- |
| Build | `build`, `test`, `check`, `clean`, `package`, `docs` |
| Run | `run`, `bench` |
| Tracking | `eval`, `infer` |
| Environment | `setup`, `doctor`, `link`, `unlink`, `config`, `env`, `where`, `status`, `container` |
| Records | `backlog`, `design` |

`Tracking` is the one domain panel a CLI is allowed. `eval` scores accuracy and belongs there;
`bench` times the tracker and is the shared verb.

`build`, `run`, `bench` and `check` come from `register_build_command`, `register_run_command`,
`register_bench_command` and `register_check_command`. `st` implements the service protocol behind
each and adds only the options its repository alone has. `test` keeps sushicore's shared
registration. `cli.py` builds the application and calls each row of `commands.REGISTRATIONS`; the
order of the rows is the order of the help page.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | Each command is one module under commands/, its work is in services/, and cli.py only assembles them | verified |
| 2 | The help page shows the shared panels, and build, run, bench and check are declared by sushicore's command surface | verified |
| 3 | deploy becomes package and paths becomes where; the old words run hidden until a fixed date | verified |
| 4 | The command reference follows the order of sushicore's canonical page | verified |

## Open questions

None.
