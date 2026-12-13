# 🍽️ Restaurant System (ICS0004)

A text-based restaurant manager written in C for the TalTech course ICS0004, Fundamentals of Programming. It was built in four releases: requirements, program logic, dynamic memory and, in the last one, file handling.

## 🍳 What it does

A guest is seated, orders from a menu of ten dishes and pays a bill that includes a 10% service fee. Behind the scenes the program tracks 33 ingredients, decides when one has run low, works out what a refill would cost and only buys it if the restaurant has enough cash. Staff can also add ingredients that were never on the original list. The list is a dynamic array, so it keeps growing as needed, and each new ingredient is written to a text file.

At the end of the day the program prints a summary of revenue, remaining cash and the tables reserved for tomorrow.

## 📋 Requirements

| Need | Details |
|---|---|
| Compiler | gcc or clang with C11 support |
| Build tool | `make` (optional, the plain gcc command works too) |
| Platform | Linux, macOS, WSL, or Windows with MinGW |
| Network | None. Everything runs offline |
| Libraries | None beyond the C standard library |

## ⚡ Getting started

```
make            # compile to build/restaurant
make run        # compile and start
make test       # run the automated checks
make clean      # delete build output
```

No make? Compile by hand:

```
gcc -std=c11 -Wall -Wextra -Wpedantic src/restaurant.c -o restaurant
./restaurant
```

On Windows PowerShell the last line is `.\restaurant.exe`.

## 🎮 A first session

1. From the main menu pick **Client Portal**, reserve a table and order a dish or two.
2. Pay the bill and note how the stock and cash change.
3. Return to the main menu and pick **Staff Management**. The password is `taltech1918`.
4. Open **Warehouse**, choose **Add New Ingredient** and enter a name, a cost and a quantity.
5. Choose **View Saved Ingredients** to see what has been written to `ingredients.txt`.

Anything that is not valid input (letters instead of numbers, an empty name, a value out of range) is rejected and asked for again.

## 🧭 Menus at a glance

| Main menu | Staff management | Warehouse |
|---|---|---|
| Client Portal | Reserve a table for tomorrow | View stock |
| Staff Management | Warehouse | Restock low items |
| Exit System | Back | Add stock to one ingredient |
| | | Add new ingredient |
| | | View saved ingredients |
| | | Back |

## 💾 How saving works

Release 4 uses the Base track: the program appends to a file and can show it again, but it does not rebuild the array from the file when it starts.

- The file is `ingredients.txt`, created in the folder you start the program from.
- Each accepted ingredient becomes one line: `name;cost;quantity`, for example `Olive Oil;5;6`.
- Rejected or cancelled entries are never written.
- Earlier lines are kept, because new lines are only appended.
- If writing fails, the ingredient stays in memory, the error is shown and the write is not retried.
- A missing file is created on the first write. Reading a missing file just reports that nothing has been saved yet.
- A `;` typed inside a name is replaced by a comma so the format cannot break.

`data/sample_ingredients.txt` shows what a small file looks like.

## 🧩 How the code is arranged

Everything is in `src/restaurant.c`. The main parts:

- Input helpers that read and validate numbers and names.
- Stock rules: whether an item is low, what a refill costs, and whether the cash covers it. The kitchen and the warehouse call the same refill function.
- Array functions that create, fill, display, grow and free the ingredient list. Growth goes through a temporary pointer so a failed `realloc` cannot lose existing data.
- Two file functions, `saveIngredient` and `showSavedIngredients`.
- The menu functions and `main`, which ties them together and frees memory at one exit point.

The other folders:

| Folder | Holds |
|---|---|
| `tests/` | `run_tests.sh`, used by `make test` |
| `docs/` | The SRS and the Software Development Completion Report |
| `data/` | A sample ingredients file |

## ✅ Checking it works

`make test` runs four scenarios, each in a throwaway folder so your own data is safe:

1. Reading before any file exists reports that there are no saved records.
2. Two valid ingredients with a rejected one between them leave exactly two lines in the file.
3. After a restart, the saved records can be read and a third can be appended; all three remain.
4. In a copy of the program pointing at a folder that does not exist, a write reports an error and never claims success.

The expected and observed results are written up in `docs/SRS_R4.docx`.

## 🛟 Troubleshooting

| Problem | Fix |
|---|---|
| `make` is not recognised on Windows | Use the plain `gcc` command above, or install MinGW or WSL |
| View Saved Ingredients says nothing is saved | Add an ingredient first, and start the program from the same folder each time |
| `ingredients.txt` appears in an unexpected place | It is created in the folder you ran the program from |
| `make test` fails on Windows | The test script needs a POSIX shell, so run it in WSL or Git Bash |

## 🚧 Limits and next steps

- Stock, cash and reservations start fresh on every run; only new ingredients are saved.
- The staff password is stored in the source code, which is fine for a course exercise but not for real use.
- Next steps: reload the array from the file at startup, save stock and cash, and split the source into several files.

## 👥 Authors

Ziya Abdurahimli, Mirfazil Saadov, Yunus Sadikhov and Aykhan Shikhaliyev.

## 📜 License

Released under the MIT License, so you are free to read, run, copy and build on this code. The full text is in the `LICENSE` file. If your team prefers to keep the code private or unlicensed, delete that file and this section.

## 🙏 Thanks

To the ICS0004 teaching staff for the assignments, the feedback after each release and the test ideas that shaped this project.
