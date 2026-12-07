# Heavy Path

A C++ solver for the **Heavy Path** problem on [optil.io](https://www.optil.io): find a simple path with the largest possible total edge weight in a large undirected graph.


## The problem

The input is an undirected weighted graph with up to 150,000 nodes and 500,000 edges, with weights from 1 to 100. The program has to output a simple path (no repeated nodes) that is as heavy as possible, within a 30-second time limit. Each test case is scored by the total weight of the printed path. A path that repeats a node or uses a nonexistent node or edge counts as a wrong answer.

Finding the heaviest simple path exactly is NP-hard (with all weights equal to 1 it contains the Hamiltonian path problem). So this solver is a **heuristic**: it outputs as heavy a path as it can find in the time limit, with no guarantee that it's optimal.

## How the solution works

The program has four main steps.

1. **Read the graph.** Self-loops are dropped. Every node's neighbour list is sorted from heaviest edge to lightest, and the average edge weight is recorded as the starting temperature for simulated annealing (step 4).
2. **Build a starting path in every connected piece of the graph.** In a DFS tree, the tree path from the root to any node is a valid simple path. `farthest` runs a DFS that tries the heaviest edges first, from any node of the piece to the node `a` that is farthest *in the DFS tree*. A second DFS then starts from `a`. The heaviest tree path it finds becomes the starting path of that piece. The program also records the sum of the heaviest edge at each node as the piece's **bound**. No path in the piece can be heavier than this, because each edge of a path can be charged to a different node, and that edge is at most as heavy as the node's heaviest edge.
3. **Skip pieces that can't win, and share the time.** Pieces are sorted by starting score, from highest to lowest. A piece is skipped if its bound can't beat the best starting score. It is also skipped if its bound is at most the best score found so far, including scores reached by annealing earlier pieces. Time from skipped pieces isn't wasted: each piece that does get annealed receives a share of the remaining time equal to its bound divided by the total bound of the pieces not yet handled.
4. **Improve the chosen pieces with `anneal`**, which runs simulated annealing on one path. A small random change is kept if the score doesn't drop. A change that lowers the score by `d` is kept with probability `e^(-d/T)`. The temperature `T` starts at the average edge weight and falls to 1% of that by the end of the piece's time, so early changes explore and late changes only improve the result. Because the search can wander away from a high-scoring path, the best path seen so far is saved, by a copy made at most once per path-length iterations to keep the copying cost low. After the last piece, the best path from all pieces is printed.

### The moves

The path is stored in an array `path`, and `pos[v]` gives each node's index (`-1` if the node isn't on the path). All changes happen at the right end of the path. Every 4096 iterations the whole path is reversed so the other end gets changed too. Each iteration picks a move at random: `regrow` 4 times in 32, `detour` 2 times in 32, and `end_move` the rest of the time.

- **`end_move`:** pick a random edge `e–v` at the end node `e`.
  - If `v` isn't on the path, extend the path to `v`.
  - If `v` is the node just before `e` on the path, remove `e` (retract the end).
  - Otherwise, **rotate**: `… v – x … e` becomes `… v – e … x`, which reverses the part after `v`. Only two edges change, so the score changes by `w(v, e) − w(v, x)`.
- **`regrow_move`:** cut up to 16 nodes off the end, then walk to random unused neighbours until stuck. The result is kept or undone as one annealing decision.
- **`detour_move`:** from a random node of the path, explore unused nodes with a small DFS and rejoin the path up to 24 nodes further on. The detour replaces the stretch of path it skips.

## Layout of the file

| Lines | Part | What it holds |
|---|---|---|
| 5–38 | Setup | time limit, `Edge`, neighbour lists, `weight(u, v)`, `accept`, and the array helpers `add`, `remove_last`, `reverse_from` |
| 41–125 | Moves | `end_move`, `regrow_move`, `detour_move` |
| 127–155 | Annealing | `Piece`, and `anneal`, which cools the temperature, picks moves and keeps a copy of the best path |
| 158–181 | Start | `farthest`, the DFS used for the starting paths |
| 183–240 | Main | reads the graph, builds one starting path per piece, anneals each piece that could win, prints the best path |

## Input and output

The first input line is `N M`, followed by `M` lines `u v w`, one per edge. Nodes are numbered from 0. The program prints `k`, then the `k` node ids of the path in order.

## Build and run

```bash
g++ -O2 -o hpath heavy_path_Solution.cpp
./hpath < input.txt
```

Example input (5 nodes, 6 edges):

```
5 6
0 1 10
1 2 7
2 3 9
4 0 8
1 3 2
0 2 1
```

Output:

```
5
4 0 1 2 3
```

That path weighs 8 + 10 + 7 + 9 = 34. Note that the program always uses its full 28-second budget, even on tiny inputs.

## Things to know

- The program must not read command-line arguments, because the judge may pass some.
- It stops by itself at 28 seconds. It doesn't handle `SIGTERM`, so it won't react if the judge asks it to stop earlier.
- Self-loops are ignored and nodes with no edges are skipped. If a graph has no usable edges, the output is a one-node path.
