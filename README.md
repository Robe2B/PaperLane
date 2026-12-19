# Paperlane · Stationery store

**Kashaf ul Eman and Zaina** · CS216L Data Structures Lab · BSCGD-F-24-A&B

A C++17 console application for a fictional shop with 100 products. The assignment requires an interactive console, object-oriented design, multiple data structures and file storage. This single-operator classroom simulation uses standard C++ containers and whole Pakistani rupees. No online payment or web server is involved.

- [Start here](START_HERE.md) for launch instructions and a working example.
- [Workflow and algorithms](WORKFLOW.md) for the source map and data structures.
- [Four-page project report](docs/Paperlane-Report.pdf) for the assignment.
- [Viva guide](docs/VIVA.md) for a two-member demonstration.

Run `make run` from the extracted Paperlane folder on Linux. Use `make test` to build and run isolated tests, including all 100 product IDs and a simulated checkout across restarts. The tests never use your saved shop. Use `make clean` to remove the two compiled programs.

## Project checkpoint

The initial version implements all five modules in the assignment. Application data is local. The project starts from data/catalog.txt and saves confirmed changes into data/store.txt. The ZIP includes the starter catalog and excludes runtime saves and compiled binaries. Run one instance per folder. If the data file is damaged, the program exits rather than replacing it. Keep a backup of that file if you want to preserve orders.

The editable report source is docs/report.html. It references the rendered terminal captures in docs/screenshots. WeasyPrint can regenerate the PDF with `weasyprint docs/report.html docs/Paperlane-Report.pdf`. The application itself has no Python dependency.

For a future chat, specify the folder and ask to read README.md, START_HERE.md and WORKFLOW.md before editing. This project is independent of PARADOX.
