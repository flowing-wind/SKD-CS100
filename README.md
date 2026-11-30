# CS100 Fall 2026 · HW6 starter files

Submit `p1.cc`, `p2.cc` and `p3.cc` at the top level of one GitHub repository to
**HW6_programming**. They contain header-style code and should not define `main`.
Gradescope uses trusted test drivers and supplies its own copy of the P2 support
header. Keep the original `#include "expr.hpp"` in `p2.cc`.

- P1: complete the Expression implementation in `p1.cc`.
- P2: implement `typeCheck` in `p2.cc`. The P2 expression model is supplied in `p2-examples/expr.hpp`.
- P3: adapt your Dynarray from HW5 in `p3.cc`.

Run these commands from the repository root after implementing the relevant part:

```sh
g++ -std=c++17 p1-examples/compile_test.cpp -o p1_compile_test
g++ -std=c++17 p1-examples/example.cpp -o p1_example
g++ -std=c++17 -I p2-examples p2-examples/example.cpp p2-examples/parse.cpp -o p2_example
```

[Full handout](https://vsplab.cn/courses/cs100/hw6/)
