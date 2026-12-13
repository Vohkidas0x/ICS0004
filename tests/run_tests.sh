#!/bin/sh
# Release 4 (Base) tests. Run from the project root with: make test
# Each test runs the program in a fresh temporary folder, so your own
# ingredients.txt is never touched.

ROOT=$(pwd)
BIN="$ROOT/build/restaurant"
LOGIN='2\ntaltech1918\n2\n'      # Staff Management > password > Warehouse
pass=0; fail=0

check() {   # check "name" "yes|no"
    if [ "$2" = yes ]; then echo "PASS  $1"; pass=$((pass+1))
    else echo "FAIL  $1"; fail=$((fail+1)); fi
}

TMP=$(mktemp -d); cd "$TMP" || exit 1

# T1 Missing file: reading reports that no saved records exist
printf "${LOGIN}5\n1\n6\n3\n" | "$BIN" > out.txt
grep -q "No saved records exist" out.txt && r=yes || r=no
check "T1 missing file reported on read" $r

# T2 Records: two accepted, a rejected attempt between them
printf "${LOGIN}4\nOlive Oil\n5\n6\n1\n4\n\nBlack Pepper\nabc\n3\n12\n1\n6\n3\n" | "$BIN" > out.txt
[ "$(cat ingredients.txt)" = "Olive Oil;5;6
Black Pepper;3;12" ] && r=yes || r=no
check "T2 only the two accepted records are saved" $r

# T3 Restart: read both, then append a third
printf "${LOGIN}5\n1\n4\nSaffron\n8\n5\n1\n5\n1\n1\n1\n6\n3\n" | "$BIN" > out.txt
[ "$(wc -l < ingredients.txt)" -eq 3 ] && grep -q "Olive Oil" out.txt \
    && grep -q "Saffron" out.txt && r=yes || r=no
check "T3 restart: earlier records read, third appended, all three remain" $r

# T4 Write error: use a folder that does not exist (test copy of the program)
cd "$ROOT" || exit 1
sed 's#"ingredients.txt"#"no_such_folder/ingredients.txt"#' src/restaurant.c > "$TMP/bad.c"
gcc -std=c11 "$TMP/bad.c" -o "$TMP/bad" 2>/dev/null
cd "$TMP" || exit 1
rm -f ingredients.txt
printf "${LOGIN}4\nSalt\n2\n3\n1\n1\n1\n6\n3\n" | ./bad > out.txt
grep -q "Not saved" out.txt && ! grep -q "Saved to" out.txt && r=yes || r=no
check "T4 failed write is reported and no success message is shown" $r

cd "$ROOT"; rm -rf "$TMP"
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
