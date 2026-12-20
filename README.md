# Memory Allocation Simulator

A Windows desktop simulator for First Fit allocation, external fragmentation, and FIFO waiting requests. It models a fixed pool of 100 memory units, numbered 0 through 99.

## Run on Windows

1. Extract the ZIP into a folder.
2. Open `MemoryAllocationSimulator.exe` inside the extracted folder.
3. Enter a size from 1 to 100 and click **Allocate** or press **Enter**. The app assigns program IDs such as P1, P2, and P3.
4. Click an allocated segment in the memory bar or its row in **Memory blocks**, then click **Free selected**. Use **Reset** to start a new run.

Scroll within either list to see additional rows.

## Demonstrate fragmentation

| Action | Expected result |
| --- | --- |
| Allocate 30, then allocate 20 | P1 uses 30 units, P2 uses 20, and the last 50 are free. |
| Select and free P1 | The bar shows free 30, P2 20, and free 50. |
| Allocate 60 | P3 waits. The app shows 80 free units in total and a largest free block of 50 units. |
| Select and free P2 | The neighboring free blocks merge. P3 automatically receives 60 units and 40 remain free. |

First Fit scans the doubly linked list from the lowest address. It splits a larger free block, and it uses an exact-fit block as a whole. After a release, the simulator merges neighboring free blocks and admits waiting programs from the front of the queue until the next request cannot fit. New requests join the back when others are already waiting.

## Source and rebuild

| File | What it contains |
| --- | --- |
| `MemorySimulator.h` | Block and request nodes, plus the queue and simulator declarations. |
| `MemorySimulator.cpp` | Queue operations, First Fit, splitting, merging, and waiting request processing. |
| `main.cpp` | raylib rendering and input. |
| `build.cmd` | The Windows build command. |

To rebuild, use a 64-bit MinGW-w64 C++ compiler such as MSYS2 UCRT64 `g++`. Open PowerShell in the extracted folder and run `.\build.cmd`.

The `raylib` folder contains the raylib 5.5 header, static library, and license from the [official release](https://github.com/raysan5/raylib/releases/tag/5.5).

