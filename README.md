# Restaurant System

A console restaurant program written in C for TalTech ICS0004. It handles table
reservations, multi-dish orders, billing, ingredient stock, supplier restocking
and an end-of-day summary. Ingredients live in a dynamic array that grows as new
ingredients are added.

**Release 4 (Base track):** every new ingredient is appended to `ingredients.txt`,
and a warehouse menu option displays the saved records. The array is not restored
from the file at startup.

## Build and run

```
make          # build to build/restaurant
make run      # build and start the program
make test     # run the Release 4 tests
make clean    # remove build output
```

Without `make`:

```
gcc -std=c11 -Wall -Wextra -Wpedantic src/restaurant.c -o restaurant
./restaurant            # Windows PowerShell: .\restaurant.exe
```

`ingredients.txt` is created in the folder you run the program from.
`data/sample_ingredients.txt` shows the format.

## Saved file format

One line per ingredient, fields separated by `;`:

```
name;cost;quantity
Olive Oil;5;6
```

## Try the file feature

1. Start the program and choose Staff Management.
2. Enter the staff password (`taltech1918`), then Warehouse.
3. Add New Ingredient, then View Saved Ingredients.

## Project layout

| Path | Contents |
|---|---|
| `src/restaurant.c` | Program source |
| `tests/` | Release 4 test script |
| `docs/` | SRS and Software Development Completion Report |
| `data/` | Sample data file |

## Team

Ziya Abdurahimli, Mirfazil Saadov, Yunus Sadikhov, Aykhan Shikhaliyev
