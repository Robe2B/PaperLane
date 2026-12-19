# Start Paperlane

## Open the project

On Sufi's Linux computer, use a terminal.

```sh
cd ~/Projects/Paperlane
code .
make run
```

On another computer, extract the ZIP first and open a terminal inside the folder containing Makefile. Run `make run`. You need GNU Make and a C++17 compiler such as g++. In VS Code, Terminal → Run Task → Paperlane Run does the same thing. Compile the complete project together. The individual .cpp files depend on one another.

Use a terminal at least 80 columns wide. Enter a number and press Enter for each prompt. After each action, press Enter at the return prompt. If you make an input mistake, the menu appears again. Type 0 at the main menu to quit.

## Start with this 60-second challenge

1. Run `make demo` in the project folder. It works even when someone else is running the saved shop. Changes disappear on exit.
2. Choose **8** and enter **101** as the starter ID. Give the shopper a budget of **700**. Three products cost PKR 660. Enter **n** and press Enter again to return.
3. Choose **8**, **101**, **1000**. The pencil case now fits. Four categories cost PKR 985. Enter **y** and press Enter again.
4. Choose **3**, then **2** to undo the whole kit, or **3**, then **3**, then **y** to check out instead.
5. After checkout choose **4**, then **1** to see the receipt. Use **0** at the main menu to leave.
6. Run `make run` for the normal shop. This mode saves your changes. Only one normal session per folder can edit the store at a time.

The budget is for the whole replacement kit. Repeating an identical kit leaves your undo history unchanged. The preview never changes the cart or stock. Stock changes when you confirm checkout.

## Try one sale

The example assumes a fresh starter catalog. Each comma separates two inputs. Press Enter after every input and once again when the screen says “Enter to return”.

| Goal | Inputs | Result |
|---|---|---|
| Search the catalog | 1, 3, Notebooks | Ten notebooks appear. |
| View related items | 5, 1, 101 | A pen is directly linked. A pencil case is two steps away. |
| Put two journals in the cart | 3, 1, 101, 2 | PKR 900 |
| Put three pens in the cart | 3, 1, 111, 3 | PKR 1,170 |
| Undo the pen edit | 3, 2 | PKR 900 |
| Restore the pens | 3, 1, 111, 3 | PKR 1,170 |
| Confirm checkout | 3, 3, y | Order #1. Journals drop from 4 to 2. Pens drop from 10 to 7. |
| Read the receipt | 4, 1 | Both purchase prices appear. |
| Rank up to three sellers | 6, 1, 3 | The pen leads. Unsold items are excluded. |
| Review low stock | 6, 2 | Products with five or fewer units appear. |
| Review recent changes | 7 | Newest events appear first. |

## Add 8, remove 3, add 7

Start with an empty practice cart using `make demo`. Product 112 is a Blue Gel Pen with 17 units in stock. Enter the values separately. Press Enter at the return prompt after each row.

| Cart action | Inputs | Units in cart |
|---|---|---|
| Add eight | 3, 4, 112, 8 | 8 |
| Remove three | 3, 5, 112, 3 | 5 |
| Add seven more | 3, 4, 112, 7 | 12 |

Option 1 inside the cart sets the exact quantity. Options 4 and 5 change it by the amount entered. Removing all remaining units deletes the line. Choose 3 then 2 to undo the last edit.

## Other controls

- Main menu 2 manages inventory. Choose 1 to add a product, 2 to replace its details, or 3 to delete after confirmation. The first new ID is 201. If an edit changes the price of an item in the cart, compare the old and new totals. Press y to accept the entire edit. Any other response cancels it. Earlier receipts keep their original prices. Use a name of up to 28 characters and a category of up to 16.
- Main menu 3 sets the total quantity for a product. Enter 0 as the quantity to remove it. Checkout, stock reductions and product deletion clear the undo stack. Undo is available only in the running session.
- Main menu 5 manages connections. Choose 2 to link two IDs or 3 to unlink them. Try 101 and 131. Check option 1 to see the effect.
- Exit with 0. Run `make run` again to check that the last saved cart, inventory, receipts, connections and activity return automatically. No separate load command is required.
- Use make demo to practise without touching saved orders.


## When something goes wrong

- If you see “Cannot lock this store”, close the other saved session. A leftover lock file by itself does not prevent startup. Use `make demo` to practise separately.
- If an edit cannot be saved, it is discarded. Check disk space and whether the data directory is writable before retrying. If a checkout failed, look in Order history before placing it again.
- If Paperlane reports invalid data, keep the damaged file and make a copy before investigating. To start fresh, close the store and move data/store.txt to a separate backup folder. The next normal run starts from data/catalog.txt. You can use demo mode without moving anything.
- Do not edit the store file while Paperlane is running. The stock and orders shown in the running program come from the last successful load or edit.
