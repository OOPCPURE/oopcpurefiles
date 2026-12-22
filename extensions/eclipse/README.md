# OOPCpure for Eclipse CDT

One plug-in, `com.oopcpure.cdt`, for every Eclipse CDT based IDE: **Eclipse CDT**, **Simplicity Studio** (Silicon Labs),
**Code Composer Studio** (TI, the Eclipse based releases) and **MCUXpresso IDE** (NXP). It checks your classes against
the OOPCpure standard, shows the findings in the **Problems** view, applies safe fixes and creates new classes.
The 12 Python tools it runs are packed inside the jar; the machine needs only Python.

## Requirements

- An Eclipse CDT based IDE (Eclipse 4.x or later with the CDT, Java 11 or later).
- Python 3.8 or later on the `PATH` (`python`, `py` or `python3`), or its path in *Preferences > OOPCpure*.

## Install

1. Download `com.oopcpure.cdt_0.1.1.v20261221.jar` from this folder.
2. Copy it to the `dropins` folder of the IDE (the folder that holds the IDE's `plugins` folder).
3. Start the IDE once with the `-clean` option (Linux and macOS: `./eclipse -clean`; Windows: `eclipse.exe -clean`).
   Use the IDE's own launcher name: `simplicity-studio`, `ccstudio`, `mcuxpressoide` and so on.
4. An **OOPCpure** menu and toolbar appear. If they do not, open *Help > About > Installation Details > Plug-ins* and
   look for "OOPCpure for Eclipse CDT"; the IDE's *Error Log* view says why a plug-in did not load.

When a newer jar replaces an older one in `dropins`, start the IDE with `-clean` again: Eclipse caches by version.

## Use

Open a project with `Class_*.c` and `Class_*.h` files and use the **OOPCpure** menu:

| Command | Shortcut | What it does |
|---|---|---|
| Run Checker (project) | `Ctrl+Alt+O` then `P` | checks the class modules of the project; findings go to the Problems view |
| Run Checker (current file) | `Ctrl+Alt+O` then `C` | checks the open file in full |
| Autofix | `Ctrl+Alt+O` then `F` | applies every decidable fix to the open file |
| Guideline Compliance Summary | `Ctrl+Alt+O` then `G` | opens `OOPCpure_GCS.md` |
| New Class | `Ctrl+Alt+O` then `N` | creates `Class_<Name>.h` and `.c` |
| Fix file names | `Ctrl+Alt+O` then `R` | previews and applies the renames |

A Quick Fix (`Ctrl+1`) on a finding applies only that fix. Content Assist offers the templates `oopcpure-class`,
`oopcpure-method`, `oopcpure-method-void` and `oopcpure-for`.

While the setting *oopcpure.checkPaths* is at its default (`source`) and the project has no `source` folder, the project
folder itself is checked. A value you write is never replaced.

The tools are extracted once to the plug-in's state folder. A `tools` folder with `oopc_project.py` found above the
project, or a path set in the preferences, takes precedence over the packed ones.

## Verified

Eclipse IDE 2026-12 with CDT 12.7, Java 25 runtime (2026-12-21): the plug-in compiles against the CDT, the bundle
resolves, activates without errors, extracts its 12 tools, and the extracted checker reports 8 files, 5 errors and
1 warning on the sample folder of the VS Code extension. The menu commands were not driven by hand in that run.
The vendor IDEs were not available for the test.

## Licence and author

Zlib. Copyright (c) 2026 OOPCpure Laboratories Inc. Author: Celso de Oliveira,
<celso.olvra@oopcpure.com>, <talkwithus@oopcpure.com>.
