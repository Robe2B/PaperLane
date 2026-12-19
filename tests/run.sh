#!/bin/sh
set -eu
root=$1
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir data
cp "$root/data/catalog.txt" data/
"$root/store_tests"
printf 'x\n\n1\n2\n101\n\n3\n1\n101\n2\n\n3\n1\n111\n3\n\n3\n3\ny\n\n0\n' | "$root/paperlane" > first
grep -q 'Enter a whole number' first
grep -q 'Order #1 confirmed  /  PKR 1170' first
printf '4\n1\n\n5\n1\n101\n\n6\n1\n3\n\n7\n\n0\n' | "$root/paperlane" > second
for expected in 'RECEIPT #1' 'Two steps' 'Revenue  PKR 1170' 'Checkout #1'; do
    grep -Fq "$expected" second
done
printf '2\n1\nTrial\nDesk\n20\n3\n\n2\n2\n201\nTrial Pad\nDesk\n50\n4\n\n2\n3\n201\ny\n\n0\n' | "$root/paperlane" > third
grep -q 'Product deleted' third
printf 'damaged' > data/store.txt
if "$root/paperlane" </dev/null 2> error; then exit 1; fi
grep -q 'Invalid store data' error
grep -q '^damaged$' data/store.txt
echo "Menu, restart, validation and damaged file checks passed."
printf '8\n101\n700\nn\n\n8\n101\n1000\ny\n\n3\n2\n\n0\n' | "$root/paperlane" --demo > demo
grep -q 'Categories: 3    Total: PKR 660    Left: PKR 40' demo
grep -q 'Categories: 4    Total: PKR 985    Left: PKR 15' demo
grep -q 'Cart updated. Total PKR 0' demo
grep -q '^damaged$' data/store.txt
if flock data/store.lock "$root/paperlane" </dev/null 2> locked; then exit 1; fi
grep -q 'Cannot lock' locked
echo "Demo isolation, kit menu and concurrent writer checks passed."
printf '3\n4\n112\n8\n\n3\n5\n112\n3\n\n3\n4\n112\n7\n\n3\n4\n112\n2147483647\n\n3\n5\n112\n13\n\n3\n2\n\n3\n5\n112\n5\n\n0\n' | "$root/paperlane" --demo > quantities
grep -q 'Not enough stock' quantities
grep -q 'Cannot remove more' quantities
test "$(sed -n 's/.*Cart updated.*Units: //p' quantities | paste -sd, -)" = "8,5,12,5,0"
echo "Cart addition, subtraction, bounds, undo and removal passed."

# Prove that cancellation and failed writes preserve both disk and live state.
cp data/catalog.txt data/store.txt
printf '3\n1\n101\n2\n\n0\n' | "$root/paperlane" > setup
cp data/store.txt before
printf '2\n2\n101\nJournal\nNotebooks\n500\n4\nn\n\n3\n3\nn\n\n0\n' | "$root/paperlane" > cancel
grep -q 'Current cart total PKR 900   New total PKR 1000' cancel
cmp before data/store.txt
mkdir data/store.txt.tmp
printf '3\n3\ny\n\n1\n2\n101\n\n3\n0\n\n0\n' | "$root/paperlane" > failed
grep -q 'Cannot write' failed
grep -Eq 'Dot Grid Journal +Notebooks +450 +4 +0' failed
grep -q 'Units: 2    Total    PKR 900' failed
cmp before data/store.txt
rmdir data/store.txt.tmp
printf '2\n2\n101\nJournal\nNotebooks\n500\n4\ny\n\n3\n3\ny\n\n0\n' | "$root/paperlane" > changed
grep -q 'Order #1 confirmed  /  PKR 1000' changed
echo "Cancelled edits, failed checkout rollback and confirmed price changes passed."
