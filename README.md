# Pharmacy Management System (C++ DSA)

Single-pharmacy console application built in C++ using fundamental Data Structures & Algorithms, backed by CSV persistence (`data/*.csv`).

## Project Layout

```text
pharmacy-management-system/
├── data/
│   ├── medicines.csv        # Sample medicines & expiry batches
│   ├── suppliers.csv        # Sample pharmacy suppliers
│   ├── sales.csv            # Sample daily revenue & sale receipts
│   └── graphs.csv           # Substitute, symptom-care & supplier-medicine edges
├── include/
│   └── Pharmacy.h           # Shared structs, PharmacyState, and function prototypes
├── src/
│   ├── main.cpp             # Main menu & submenus
│   ├── storage.cpp          # CSV loader/saver, initial trees/graphs, I/O helpers
│   ├── medicine_crud.cpp    # hannadesalegn7-pixel (UC-01, UC-02, UC-03)
│   ├── search_browse.cpp    # eyobarega-debug (UC-04, UC-05, UC-11)
│   ├── stock_expiry.cpp     # Lantern-7 (UC-06, UC-07, UC-08)
│   ├── checkout_advisor.cpp # eyustarX (UC-09, UC-10, UC-12)
│   ├── suppliers_returns.cpp# ermiyas-alx (UC-13, UC-14, UC-17)
│   └── reports_analytics.cpp# Ewenetu-Yemaneberhan (UC-15, UC-16, UC-18)
└── build.bat                # One-click Windows build script
```

## How to Compile & Run

On Windows (with `g++` / MinGW):
```bat
build.bat
pharmacy.exe
```
Or directly with `g++`:
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o pharmacy.exe
./pharmacy.exe
```

## Team File Ownership & Workflow

Each contributor edits **only their own `.cpp` file** inside `src/` so there are no merge conflicts:

| GitHub Username | File to Edit | Assigned Issues |
| :--- | :--- | :--- |
| `eyustarX` | `src/checkout_advisor.cpp` | `#1` (`UC-09`), `#7` (`UC-10`), `#3` (`UC-12`) |
| `ermiyas-alx` | `src/suppliers_returns.cpp` | `#4` (`UC-13`), `#5` (`UC-14`), `#6` (`UC-17`) |
| `Ewenetu-Yemaneberhan` | `src/reports_analytics.cpp` | `#8` (`UC-15`), `#9` (`UC-16`), `#10` (`UC-18`) |
| `Lantern-7` | `src/stock_expiry.cpp` | `#11` (`UC-06`), `#12` (`UC-07`), `#13` (`UC-08`) |
| `hannadesalegn7-pixel` | `src/medicine_crud.cpp` | `#14` (`UC-01`), `#15` (`UC-02`), `#16` (`UC-03`) |
| `eyobarega-debug` | `src/search_browse.cpp` | `#17` (`UC-04`), `#18` (`UC-05`), `#19` (`UC-11`) |

### Before You Start Coding
1. Pull the latest `main`:
   ```bash
   git pull origin main
   ```
2. Create a feature branch for your issue:
   ```bash
   git checkout -b uc-01-add-medicine
   ```
3. Implement your functions manually in **your own `.cpp` file** (do **not** use `std::sort`, `std::priority_queue`, `std::stack`, or `std::queue`—implement the algorithms and structures yourself!).
4. Run `build.bat` and test inside `pharmacy.exe`.
5. Commit, push your branch, and open a Pull Request referencing your issue (`Closes #<issue-number>`).
