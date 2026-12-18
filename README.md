# LayoutFix

- **Author:** Abubakir Umarov
- **Student ID:** 4247472
- **Course:** Data Structures & Algorithms II
- **Language:** C++17

LayoutFix corrects text typed in the wrong English or Russian keyboard layout. It compares both layouts and uses context to choose a word. It runs offline with 94,925 dictionary words.

## Build and run

### Windows

Install a C++17 compiler and CMake. Make sure both are available in the terminal. Extract the project, open the folder in VS Code, and run:

```powershell
.\run_demo.bat
```

The script builds the project, runs the tests, and opens the demo.

If MinGW-w64 GCC is installed, you can build without CMake:

```powershell
$sources = (Get-ChildItem .\src\*.cpp).FullName
g++ -std=c++17 -O3 -Iinclude $sources -o layoutfix.exe -luser32
.\layoutfix.exe --test
.\layoutfix.exe --demo
```

VS Code is an editor, not a C++ compiler. Use a UTF-8 terminal to display Russian text.

### Linux

Install a C++17 compiler and run:

```bash
g++ -std=c++17 -O3 -Wall -Wextra -Wpedantic -Iinclude src/*.cpp -o layoutfix
./layoutfix --test
./layoutfix --demo
```

## Demo

Type each input and press Enter.

| Input | Expected output |
| --- | --- |
| `Ghbdtn vbh!` | Привет мир! |
| `Ghbdtnr` | Привет |
| `eybdthcbntn` | университет |
| `ext,ybr` | учебник |
| `Ш дшлу куфвштп ищщлы.` | I like reading books. |
| `Запушить в git` | Запушить в git |

Commands:

- `/undo` - Remove and show the latest correction record.
- `/recent` - Show the last 256 input characters, excluding separators.
- `/reset` - Clear the recent input and word context.
- `/context` - Show how word context changes a decision.
- `/test` - Run the 49 regression checks.
- `/eval` - Run the accuracy evaluation.
- `/bench` - Run the lookup benchmark.
- `/quit` - Exit.

## Data structures

| Structure | Purpose |
| --- | --- |
| Circular buffer | Stores 256 input characters and 32 correction records. |
| Radix tree | Finds exact words and prefixes in the dictionaries. |
| BK-tree | Finds similar words using Levenshtein distance. |
| Bigram graph | Uses the previous word to help choose the next word. |

The small dictionary is kept for comparison. The full dictionary contains 46,695 English and 48,230 Russian words. See [data/README.md](data/README.md) for the dictionary source and license.

## Tests and benchmarks

Run these commands using the executable built above (use `.\layoutfix.exe` on Windows).

```bash
./layoutfix --test
./layoutfix --eval
./layoutfix --bench
```

- Regression checks: 49/49 passed.
- Accuracy evaluation: 150 development cases and 60 additional cases. The expanded engine matched 206/210 expected outputs.
- Lookup benchmark: 100,000 generated keys and 10,000 exact lookups per index.
- Peak memory on Linux: `python3 tools/peak_rss.py ./layoutfix`.

Full results are in [verification.txt](verification.txt). The evaluation uses selected examples. Unknown words and ambiguous inputs may still be missed.

## Optional Windows Notepad mode

Run `.\layoutfix.exe --hook` (or `/hook` in the demo). It works only with supported classic Notepad Edit controls, not all Windows applications.

- F7: Attach to the focused field with the caret at the end.
- F8: Undo the last replacement and detach.
- F9: Detach.
- F10: Exit.

Only new text followed by whitespace is corrected. This mode needs testing on a compatible Windows system.
