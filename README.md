# Mini-VectorForge

A small in-memory vector search engine in C++ for my OOP assignment. You can insert vectors, delete them, and search for the closest ones using L2, cosine or dot product distance. Every insert and delete is saved in a log file (`vectors.log`), so the data comes back when the program is restarted.

## Files

- `vector.cpp` - the whole engine and the CLI
- `tests.cpp` - the automated tests

## How to build and run the CLI

```
g++ -std=c++20 vector.cpp -o vectorforge
./vectorforge
```

The program first asks for the distance metric (`l2`, `cosine` or `dot`) and then the dimension of the vectors. After that you can type these commands:

```
INSERT <id> <v1> <v2> ... <vn>
DELETE <id>
SEARCH <k> <q1> <q2> ... <qn>
RECOVER
QUIT
```

Example:

```
Enter metric (l2/cosine/dot): l2
Enter dimension: 3
>ENTER THE COMMAND  :  INSERT 1 1 2 3
>ENTER THE COMMAND  :  INSERT 2 4 5 6
>ENTER THE COMMAND  :  SEARCH 1 1 2 2
ID :1---distance :1
>ENTER THE COMMAND  :  QUIT
```

Note: the log is saved in `vectors.log` in the folder you run from. Use the same dimension each time you reuse it. If you want a different dimension, delete `vectors.log` first.

## How to build and run the tests

```
g++ -std=c++20 tests.cpp -o tests
./tests
```

Only compile `tests.cpp` (it already includes `vector.cpp`). If everything is fine it prints `ALL TESTS PASSED SUCCESSFULLY!`.

The tests check the three distance formulas, top-3 and top-5 search on 25 vectors, update and delete, edge cases (empty engine, k = 0, k bigger than the number of vectors, wrong dimension, deleting a missing id) and crash recovery from the log file.
