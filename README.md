# InterSchem

InterSchem is a flowchart editor written in C++ using WinBGIm. You can draw a flowchart representing the logic of an algorithm, execute it directly in the application, or generate equivalent C++ code.

## Screenshots

### Euclidean algorithm

![Euclidean algorithm flowchart and generated C++ code](screenshots/euclid_flowchart.png)

### Running a flowchart

![Euclidean algorithm execution](screenshots/euclid_execution.png)

### IF/ELSE branching

![IF/ELSE flowchart and generated C++ code](screenshots/if-else.png)

## Features

- Create and edit flowcharts using Start, Stop, Read, Write, Assignment, and IF blocks.
- Connect blocks with orthogonal paths routed using Dijkstra's algorithm.
- Run diagrams with an interpreter that supports integer variables, arithmetic expressions, conditions, and `while` loops.
- Generate C++ code for supported `if`/`else` and `while` structures.
- Save diagrams and load them again later.

## Operators

**Arithmetic (Assignment expressions and IF operands):**

| Operator | Meaning | Example |
| --- | --- | --- |
| `+` | Addition | `a + b` |
| `-` | Subtraction | `a - b` |
| `*` | Multiplication | `a * b` |
| `/` | Integer division | `a / b` |
| `%` | Remainder | `a % b` |
| `+x`, `-x` | Unary plus and minus | `-a` |
| `( )` | Grouping | `(a + b) * 2` |

**Comparisons (IF blocks):** `==` (equal), `!=` (not equal), `<` (less than), `<=` (less than or equal), `>` (greater than), `>=` (greater than or equal).

Use `=` to assign a value in an Assignment block, for example `result = (a + b) * 2`. IF blocks take a comparison such as `result >= 10`. Expressions work with integers and previously defined variables.

## Controls

| Action | Control |
| --- | --- |
| Open the block menu | Click **Menu** |
| Add a block | Select it from the menu |
| Move a block | Left-click and drag |
| Edit a block | Right-click it, edit the text, then press **Enter** |
| Connect blocks | Middle-click the source block, then middle-click the destination |
| Delete a block | Hover over it and press **E** |
| Run the diagram | Click **Run** |
| Generate C++ code | Click **Build** |
| Select a filename | Click **File**, enter the name **without `.txt`**, then press **Enter** |
| Save a diagram | Click **Save** to write the current diagram to the selected `.txt` file |
| Load a diagram | Click **Load** to open the selected `.txt` file |
| Close the application | Press **Escape** (normal mode) |

**Saving and loading:** The default filename is `interschem`, so **Save** writes to `interschem.txt` unless you choose another name through **File**. You only need to set the filename once. The selected name stays active, so you can press **Save** repeatedly to overwrite that file with your latest changes, or press **Load** repeatedly to reload its contents. Both actions take effect immediately when clicked; you do not need to enter the filename again unless you want to switch files.

**Connections:** For most blocks, you can middle-click anywhere on the source block. For an **IF block**, click the **left half** to start a **YES** connection or the **right half** to start a **NO** connection. The second middle-click selects the destination block.

## Block input examples

| Block | Input |
| --- | --- |
| Read | `x, y` |
| Assignment | `sum = x + y` |
| IF | `sum > 10` |
| Write (variables) | `sum` or `x, y` |
| Write (text) | `"Done"` or `"Hello, world!"` |

To display text, put it between double quotes in a **Write** block. For example, `"Hello, world!"` prints `Hello, world!` in the output console, without the quotes. Without quotes, Write treats the input as variable names and displays their values (for example, `sum` prints `sum = 12` if `sum` is 12).

**Read** accepts variable names separated by commas, such as `x, y`. **Assignment** accepts an expression like `sum = x + y`. **IF** accepts a comparison like `sum != 0` or `x % 2 == 0`.

To make a `while` loop, connect one branch of an IF block back to an earlier block and use the other branch to exit the loop. The interpreter supports loops, and the code generator can turn supported loop structures into C++ `while` statements.

## Building

The project uses **C++17** and **WinBGIm** and can be built with **Code::Blocks** and MinGW.

1. Download [WinBGIm](https://winbgim.codecutter.org/). You need `graphics.h`, `winbgim.h`, and `libbgi.a`.
2. Copy `graphics.h` and `winbgim.h` to your MinGW `include` directory, and `libbgi.a` to its `lib` directory.
3. Create a C++ project in Code::Blocks, add `main.cpp` and all `.cpp` files in `src/`, and add `src/` to the compiler's include directories.
4. Open **Project → Build options → Linker settings** and add the following under **Other linker options**:

   ```text
   -lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32
   ```

5. Build and run the project.

Make sure your WinBGIm library is compatible with your MinGW compiler and architecture.

## Files

Diagrams are saved as `.txt` files, while **Build** creates a separate `.cpp` file with the same name. Both are written to:

```text
D:\InterSchemSaves\
```

For example, saving and building a diagram named `example` creates:

```text
D:\InterSchemSaves\example.txt
D:\InterSchemSaves\example.cpp
```

Create the directory before using Save or Build. To use a different location, change `File_Path` in `src/state.cpp`.

## Examples

The `tests/` directory contains sample diagrams (`.txt`) and their generated C++ code (`.cpp`):

| Example | What it demonstrates |
| --- | --- |
| `arithmetic` | Reading two numbers, adding them, and printing the result |
| `if-else` | Branching based on a comparison |
| `while-loop` | Repeating instructions using a `while` loop |
| `euclid` | Finding the greatest common divisor using the Euclidean algorithm |

To load any of these test diagrams, copy its `.txt` file to `D:\InterSchemSaves\`, click **File** and enter the filename without the `.txt` extension (for example, `euclid`), then press **Load**. You can use **Run** to execute it or **Build** to generate C++ code.

## Source code

The main event loop is in `main.cpp`. The other files are under `src/`:

- `shapes` — block types, drawing, positions, and hit detection.
- `block_creation` — functions that create Start, Stop, Read, Write, Assignment, and IF blocks.
- `events` — mouse and keyboard input, dragging, editing, connecting, and deleting blocks.
- `ui` — drawing the editor, menus, code panel, and output console.
- `app_init` — window initialization, menus, buttons, and their callbacks.
- `routing` — routing connections around blocks using Dijkstra's algorithm.
- `parser` — input formatting, arithmetic expression evaluation, and variable parsing.
- `interpreter` — diagram validation and execution, including conditions, input, and output.
- `codegen` — generating C++ source code from the diagram.
- `storage` — saving and loading diagrams.
- `state` — shared application state, including blocks, connections, variables, and console data.

Blocks are stored using `std::unique_ptr`; connections keep non-owning pointers to those blocks.
