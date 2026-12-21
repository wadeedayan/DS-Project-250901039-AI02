Benchmark summary at N = 100000 (time in ms, memory in MB)

| Operation | Dynamic Array | Doubly Linked List | Hash Table + BST | STL Reference (comparison only) | Fastest (from scratch) |
|---|---|---|---|---|---|
| Adding all N songs | 152.98 | 82.78 | 393.24 | 379.69 | Doubly Linked List |
| 1000 title searches | 347.89 | 1522.67 | 3.45 | 2.49 | Hash Table + BST |
| 500 removes | 4164.66 | 2934.05 | 2.54 | 2.81 | Hash Table + BST |
| 100,000 play-next calls | 1.85 | 2.98 | 3.38 | 3.92 | Dynamic Array |
| 3 shuffles | 170.82 | 37.55 | 35.85 | 90.23 | Hash Table + BST |
| 10,000 mixed operations (stress test) | 15319.00 | 28594.90 | 1448.08 | 2907.40 | Hash Table + BST |
| Memory after load (MB) | 14.87 | 12.54 | 18.04 | 25.27 | Doubly Linked List |
