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

## Other controls

- Main menu 2 manages inventory. Choose 1 to add a product, 2 to replace its details, or 3 to delete after confirmation. The first new ID is 201. Use a name of up to 28 characters and a category of up to 16.
- Main menu 3 sets the total quantity for a product. Enter 0 as the quantity to remove it. Checkout, stock reductions and product deletion clear the undo stack. Undo is available only in the running session.
- Main menu 5 manages connections. Choose 2 to link two IDs or 3 to unlink them. Try 101 and 131. Check option 1 to see the effect.
- Exit with 0. Run `make run` again to check that the last saved cart, inventory, receipts, connections and activity return automatically. No separate load command is required.
- To try a clean demonstration without losing existing orders, extract the supplied ZIP into a different folder.
