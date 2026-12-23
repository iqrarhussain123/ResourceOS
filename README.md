# ResourceOS

Intelligent computing resource allocation system, written in C++17. Jobs with priorities and CPU, RAM and GPU needs are scheduled around their dependencies. It has a text menu and an SFML dashboard.

## Data structures (all hand-built, no STL containers)

| Structure | Used for |
|---|---|
| Graph (DAG) | Job dependencies and cycle detection |
| Min-Heap | Priority ready queue (1 = most urgent) |
| Binary Search Tree | Job lookup by ID |
| Doubly Linked List | Execution history |
| Stack | Undo |
| Topological Sort (DFS) | Execution order |

## Build and run

Needs g++ with C++17 support and SFML 2.6. On Windows, MSYS2 UCRT64 works.

```bash
bash build.sh
./ResourceOS
```

or `make run`.
