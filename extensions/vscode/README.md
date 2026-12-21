# OOPCpure for VS Code

The OOPCpure checker inside VS Code: findings appear in the **Problems** panel with a clickable
`file:line:column`, safe fixes apply with one click, and new classes come from a template.
The extension runs the OOPCpure tools (plain Python, no packages to install) that are bundled in it.

## Requirements

- VS Code 1.75 or later.
- Python 3.8 or later on the `PATH` (`python`, `py` or `python3`). The extension tries them in this order;
  `oopcpure.pythonPath` sets one explicitly.

## Install

Download `oopcpure-0.5.23.vsix` from the Extensions tab of the guide (www.oopcpure.com). Your browser saves it
in the Downloads folder. No `sudo`: extensions belong to your user.

**Without a terminal:** in VS Code press `Ctrl+Shift+X`, click the `...` menu, choose **Install from VSIX...**
and pick the file in Downloads.

**With one command:** `code` reads the file from the folder the terminal is in, so first go to Downloads
(the `;` runs the second command right after the first):

```sh
# Linux (bash, zsh or PowerShell)
cd "$(xdg-user-dir DOWNLOAD)"; code --install-extension oopcpure-0.5.23.vsix --force

# macOS (zsh or bash)
cd ~/Downloads; code --install-extension oopcpure-0.5.23.vsix --force
```

```powershell
# Windows (PowerShell)
cd ~\Downloads; code --install-extension oopcpure-0.5.23.vsix --force
```

If the browser renamed the file (for example `oopcpure-0.5.23 (1).vsix`), this line installs the newest
`oopcpure*.vsix` of the Downloads folder instead (PowerShell, any system):

```powershell
code --install-extension (Get-ChildItem "$HOME/Downloads/oopcpure*.vsix" | Sort-Object LastWriteTime -Descending | Select-Object -First 1).FullName --force
```

Open a folder with `Class_*.c` and `Class_*.h` files. When VS Code asks whether you trust the folder,
answer **Yes**: in Restricted Mode the extension is disabled.

## Commands

| Command | Shortcut | What it does |
|---|---|---|
| OOPCpure: Run Checker (project) | `Ctrl+Alt+O` then `P` | checks the class modules of the folder |
| OOPCpure: Run Checker (current file) | `Ctrl+Alt+O` then `C` | checks the open file in full |
| OOPCpure: Autofix (current file) | `Ctrl+Alt+O` then `F` | applies every decidable fix |
| OOPCpure: Guideline Compliance Summary | `Ctrl+Alt+O` then `G` | opens the summary report |
| OOPCpure: New Class | `Ctrl+Alt+O` then `N` | creates `Class_<Name>.h` and `.c` from the template |
| OOPCpure: Fix file names | `Ctrl+Alt+O` then `R` | renames module files and rewrites their `#include` lines |
| OOPCpure: Help (commands and shortcuts) | `Ctrl+Alt+O` then `H` | lists every command with its shortcut |

Each fixable finding also shows a CodeLens above the line and a Quick Fix (`Ctrl+.`) that applies only that
fix. The action **OOPCpure: Fix all in file** (`source.fixAll`) can run on save:

```json
"editor.codeActionsOnSave": { "source.fixAll": true }
```

The checker saves the open files first, so it never reports findings from an older copy of the file.
The message that follows each run states the scope that ran, the build level and how many files were read.

## Settings

| Key | Default | Meaning |
|---|---|---|
| `oopcpure.pythonPath` | `python` | Python interpreter |
| `oopcpure.toolsPath` | empty | folder with the OOPCpure tools; empty uses the tools bundled in the extension |
| `oopcpure.checkPaths` | `source` | folder the project check reads. While it is left at the default and the opened folder has no `source` folder, the opened folder is checked and the message says so |
| `oopcpure.level` | `DEV` | `HOM` and `PROD` turn Required findings into errors |
| `oopcpure.checkAllFiles` | `false` | the project check reads every `.c` and `.h` file, not only `Class_*` |

## Scope of the project check

*Run Checker (project)* reads the class modules (`Class_*.c` and `Class_*.h`). A file that uses the class
macros but has the wrong name gets only the file-name check. *Run Checker (current file)* checks any open file.
Turn on `oopcpure.checkAllFiles` to read every `.c` and `.h` file of the folder.

## Verified

The extension passes its full test battery (VS Code 1.151.0, 2026-12-21), run on the packaged `.vsix`.

## Licence and author

Zlib. Copyright (c) 2026 OOPCpure Laboratories Inc. Author: Celso de Oliveira,
<celso.olvra@oopcpure.com>, <talkwithus@oopcpure.com>.
