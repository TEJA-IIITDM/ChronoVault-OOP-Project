# ChronoVault — A Temporal Mission Control Website (End-Semester Version)

ChronoVault is a small website for a fictional time-travel mission centre. The browser shows the interface
(HTML, CSS, JavaScript). A **C++17 backend** applies all the rules, stores the missions and saves them to a file.

This is the **end-semester upgrade** of the mid-semester project. All mid-semester features still work.

- Course: Object-Oriented Programming in C++ (25CS2001), IIITDM Kancheepuram — Team 43
- Repository: https://github.com/TEJA-IIITDM/ChronoVault-OOP-Project

## Features
**From the mid-semester version (kept):** dashboard, mission creation with energy reservation, mission launching,
Explorer Registry (Historian, Engineer, Guardian), Mission History, validation messages.

**New in the end-semester version:**
- Edit a planned mission (name, timeline, explorer, energy).
- Search and filter missions (text, status, explorer).
- Cancel a planned mission (energy returns to the reserve) and duplicate a mission.
- New explorer type **Scientist** (gets 20% of the mission energy back after launch).
- Put an explorer on leave / make available again.
- Statistics page (by status, explorer, timeline, completion rate, average energy).
- Energy recharge buttons on the dashboard.
- **File handling:** missions are saved to `data/missions.json` after every change and loaded when the server starts.
- Clear error messages for invalid missions, insufficient energy and unavailable explorers.

## OOP concepts implemented
| Concept | Where |
|---|---|
| Classes, objects, encapsulation | `Mission`, `ChronoVault` (private data, public methods) |
| Constructors / destructors | `Mission` (two constructors), `ChronoVault`, virtual `~Explorer()` |
| Inheritance | `Historian`, `Engineer`, `Guardian`, `Scientist` derive from `Explorer` |
| Runtime polymorphism | virtual `action()`, `energyRefund()` called through `Explorer*` |
| Composition, smart pointers | `ChronoVault` owns `std::unique_ptr<Explorer>` objects and a `Repository<Mission>` |
| **Abstraction (abstract class)** | `Explorer` has four pure virtual functions |
| **Function overloading** | `createMission(...)` (2 forms), `rechargeEnergy(...)` (2 forms), `Mission::launch(...)` (2 forms), `Mission` constructors |
| **Operator overloading** | `Mission::operator==`, `Mission::operator<`, `operator<<` |
| **Compile-time polymorphism** | function overloading + operator overloading + templates |
| **Static member** | `Mission::totalCreated()` counts missions created in this run |
| **Friend function** | `energyReport(const ChronoVault&)` reads private energy data |
| **Exception handling** | `InvalidMissionException`, `InsufficientEnergyException`, `ExplorerUnavailableException` (`include/Exceptions.h`) |
| **Templates** | `Repository<T>` class template (`include/Repository.h`) |
| **File handling** | `ChronoVault::saveToFile / loadFromFile` using `std::ofstream` / `std::ifstream` |
| **Copy constructor** | `Mission(const Mission&)`, used by `Mission::duplicate()` |
| **STL** | `vector`, `map`, `copy_if`, `find_if`, `count_if`, `accumulate`, `sort/max_element`, `transform` |

## Technologies
C++17, CMake, cpp-httplib (HTTP server, in `third_party/`), nlohmann/json (in `third_party/`), HTML, CSS, JavaScript.
No installation of extra libraries is needed — both libraries are included as header files.

## Folder structure
```
ChronoVault/
├── CMakeLists.txt
├── README.md
├── include/            ChronoVault.h  Repository.h  Exceptions.h
├── src/                ChronoVault.cpp  main.cpp
├── public/             index.html  css/style.css  js/app.js
├── third_party/        httplib.h  json.hpp
├── data/               missions.json (saved data)  sample-missions.json (example data)
├── tests/              test_chronovault.cpp  test-cases.md
└── docs/               uml/ (class diagrams)  screenshots/  midsem-screenshots/
```

## Required software (Windows)
1. **MSYS2 with MinGW-w64 GCC** (https://www.msys2.org) — install the toolchain from an MSYS2 UCRT64 terminal:
   `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-make`
2. **CMake 3.16 or newer** (included in the line above, or install from https://cmake.org).
3. A modern web browser (Chrome, Edge or Firefox). VS Code is optional (it works with its integrated terminal).

## Build and run
Open the **MSYS2 UCRT64** terminal (or a VS Code terminal where `g++` and `cmake` are on PATH), go to the project
folder, and run:

```bash
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
./build/ChronoVault public
```

In **PowerShell** the last command is:

```powershell
.\build\ChronoVault.exe public
```

Then open **http://localhost:8099** in your browser. Stop the server with `Ctrl + C`.
Run the program from the project folder, so that it can find `public/` and `data/`.

## Run the tests
```bash
cd build
ctest --output-on-failure
```
or run the test program directly: `./build/ChronoVaultTests` (PowerShell: `.\build\ChronoVaultTests.exe`).
The expected last line is `57 of 57 checks passed.`

Manual website tests are listed in `tests/test-cases.md`.

## API routes
| Method | Route | Purpose |
|---|---|---|
| GET | `/api/dashboard` | counts, energy, recent missions |
| GET | `/api/missions?search=&status=&explorer=` | list / search / filter missions |
| POST | `/api/missions` | create (`name, timeline, explorerType`, optional `energy`) |
| PUT | `/api/missions/{id}` | edit a planned mission |
| POST | `/api/missions/{id}/launch` | launch |
| POST | `/api/missions/{id}/cancel` | cancel a planned mission |
| POST | `/api/missions/{id}/duplicate` | copy a mission |
| GET | `/api/explorers` | explorer registry |
| POST | `/api/explorers/{type}/availability` | `{"available": true/false}` |
| POST | `/api/energy/recharge` | `{"amount": N}` or empty body to refill |
| GET | `/api/stats` | statistics |
| POST | `/api/save`, `/api/load` | manual save / reload of the data file |

## Data file
Data is stored in `data/missions.json` (a path can be given as the second argument:
`./build/ChronoVault public mydata.json`). To start fresh, stop the server and replace the file's content with
the empty state shown in the shipped `data/missions.json`, or delete the file. `data/sample-missions.json` has
four example missions; copy it over `data/missions.json` to try it.
