# Subway Surfers: Metro Escape

---

## Team Members

| Name | Roll Number |
| :--- | :--- |
| Awwab Ali Mirza 
| Muhammad Shaheer 
| Arslan Ali 

---

## Project Description

**Subway Surfers: Metro Escape** is a 2D three-lane endless runner and subway route-planning game written in C++17 with an interactive SFML 3.1.0 graphical interface. Instead of relying on STL containers, all ten mandatory data structures—**Array, Linked List, Stack, Queue, Binary Tree, Binary Search Tree (BST), AVL Tree, Graph, Heap (Min & Max), and Hash Table**—are implemented from scratch and tightly integrated into one continuous gameplay pipeline.

Players log in with a username before every run, dodge incoming trains and jump over barriers, collect coins and power-ups, rewind crashes in time, purchase upgrades from an alphabetical shop, and navigate a live 8-station city metro network while evading the Inspector.

---

## Features

- **Mandatory Player Login (Hash Table):** Prompts for a player name before every run; resolves returning profiles in $O(1)$ average time to preserve bank coins and best scores, or registers new players with starter coins.
- **3-Lane Endless Runner Mechanics (Array & Linked List):** Smooth lane switching (`A`/`D` or Arrow keys), jumping (`W`/`Up`), progressive speed scaling, real-time `12x3` spatial occupancy grid, and mid-list entity deletion for Magnet coin pulls, Hoverboard obstacle smashes, and off-screen cleanup.
- **Time-Rewind "Second Chance" (Stack):** Periodically snapshots player state onto a LIFO stack; pressing `R` mid-run or upon crashing pops recent snapshots to reverse time and clears immediate track hazards.
- **Adaptive Obstacle Director & Spawner (Binary Tree & Queue):** A non-BST yes/no decision tree evaluates live player speed, coins, rewind charges, and active buffs to pick balanced, solvable wave patterns and enqueues them into a FIFO spawn queue.
- **Interactive City Subway Map (Graph, Min-Heap & BFS Queue):** An 8-station weighted metro network displayed live on the right panel. Clicking any station runs **Dijkstra's Algorithm** (powered by a custom Min-Heap) to highlight the lowest-hazard path, while **BFS** tracks the Inspector's station-hop distance. Reaching the target station awards bonus score and coins.
- **Alphabetical Gear Shop (Plain BST):** Stores upgradable gear (`Hoverboard`, `Jetpack`, `Magnet`, `Rewind`, `Sneakers`, `Turbo`) in a BST for alphabetical in-order display and $O(\log n)$ item search on purchase.
- **Top-5 Leaderboard & Sequential Run Ledger (Max-Heap & AVL Tree):** Logs every completed run under an auto-incrementing sequential `RunID` into a self-balancing AVL Tree (with live height, rotation count, and All / Last-5 range query toggle) and ranks top scores via a custom Max-Heap.
- **Live Data Structures Telemetry Panel:** Dedicated `[4] DS LIVE` tab visualizing the `Array[12][3]` collision grid, last Binary Tree decision trace, Linked List/Stack/Queue sizes, AVL balance metrics, and Hash Table bucket/chain statistics in real time.

---

## Member Contributions

### Awwab Ali Mirza
- **Files:** `src/LinearDS.h`, `src/main.cpp`, core gameplay loop in `src/Game.h`
- Implemented custom **Array** (`TrackGrid`: `12x3` occupancy grid + 3-slot buff timer manager), **Singly Linked List** (`EntityList` with $O(1)$ head insertion and mid-list `removeNode`), **Stack** (`StateStack` for LIFO Time-Rewind snapshots), and templated **Queue** (`SimpleQueue<T>` for FIFO wave spawning and Graph BFS).
- Built the main 60 FPS game loop, 4-state game flow (`LOGIN`, `PLAYING`, `CRASH_PROMPT`, `GAMEOVER`), collision detection, and power-up mechanics.

### Muhammad Shaheer 
- **Files:** `src/TreesDS.h`, Shop & Run History integration in `src/Game.h`
- Implemented the non-BST **Binary Tree** (`DirectorBinaryTree` adaptive difficulty/loot decision tree with root-to-leaf trace output), **Plain BST** (`ShopBST` with alphabetical in-order traversal and search), and self-balancing **AVL Tree** (`RunAVLTree` with LL/RR/LR/RL rotations, height/rotation tracking, and ID range queries).
- Integrated the BST gear shop purchase flow and AVL run-logging/range-filtering panel.

### Arslan Ali 
- **Files:** `src/GraphHeapHashDS.h`, Login & Metro Graph integration in `src/Game.h`
- Implemented the custom **Hash Table** (`HashTable<V>` with prime-modulus polynomial hashing, separate chaining, and bucket/chain statistics), **Min-Heap** & **Max-Heap** (`MinHeap` for Dijkstra priority extraction and `MaxHeap` for Top-K leaderboard queries), and **Graph** (`MetroGraph` adjacency-list network with Dijkstra's shortest/safest path and BFS hop count).
- Integrated mandatory per-run Hash Table login, interactive station routing on the Metro map, and the Max-Heap Top-5 Leaderboard.

---

## Project Structure

```text
SubwayDS/
├── CMakeLists.txt
├── README.md
└── src/
    ├── main.cpp              # Application entry point
    ├── Game.h                # Game engine integrating all 10 structures + SFML GUI
    ├── LinearDS.h            # Custom Array, Linked List, Stack, Queue
    ├── TreesDS.h             # Custom Binary Tree, BST, AVL Tree
    └── GraphHeapHashDS.h     # Custom Min/Max Heap, Graph (Dijkstra/BFS), Hash Table