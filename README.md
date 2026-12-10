# Simple Hash Banking Application

A desktop banking simulator written in C with GTK 3 and Glade.

## Features

- Account signup and login
- Balance display, deposits, and withdrawals
- Local NEFT and UPI transfers
- Profile and UPI PIN management
- Local CSV-backed account storage

## Build and run (Windows)

Install MSYS2, then in its UCRT64 terminal install the dependencies:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gtk3 mingw-w64-ucrt-x86_64-pkgconf
```

From the repository folder, run `build_gui.bat`, then `run_gui.bat`. The run
script builds the application if the executable is missing; rebuild after
source changes with `build_gui.bat`.

## Data and security

Account data is stored locally in `data/user_data_enc.csv`; the app creates it
when saving the first account. Runtime CSVs and build outputs are git-ignored.

This is an educational simulator, not real banking software. Its custom
reversible encoding is not cryptographic hashing or secure encryption. Do not
use real credentials or financial data.
