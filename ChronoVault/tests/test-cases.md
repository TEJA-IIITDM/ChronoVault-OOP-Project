# Test cases

## A. Automated unit tests (`ChronoVaultTests`)
Run with `ctest --output-on-failure` (inside `build/`) or `./build/ChronoVaultTests`.
They check: start state, overloaded `createMission`, custom exceptions, polymorphic launch (Scientist refund),
explorer on leave, edit/cancel/duplicate, overloaded recharge, copy constructor, static counter, operators,
search/filter/statistics (STL), friend function, file save/load, damaged file, `Repository<T>`.

## B. Manual website tests (start the server, open http://localhost:8099)
| ID | Action | Expected result |
|---|---|---|
| T01 | Open dashboard on a fresh data file | 0 missions, 500 CU, 4 explorers |
| T02 | Create mission with 50 CU | Mission is Planned; reserve falls to 450 CU |
| T03 | Launch a planned Historian mission | Status Completed; action text shown |
| T04 | Submit energy 10 CU (use API or browser dev tools) | Rejected: "Energy must be between 20 and 200 CU." |
| T05 | Submit energy 250 CU (use API) | Rejected with the same message |
| T06 | Empty mission name (use API) | Rejected: "Enter a mission name and choose a timeline." |
| T07 | Launch the same mission twice | Rejected: "This mission has already been launched." |
| T08 | Reload the browser while the server runs | Data remains |
| T09 | Stop and restart the server | **Data is still there** (loaded from `data/missions.json`) |
| N01 | Create a mission and leave Energy empty | Mission is created with the default 50 CU |
| N02 | Create and launch a Scientist mission of 100 CU | Result shows "20 CU refunded"; reserve increases by 20 |
| N03 | Mission History -> Edit a planned mission | Details and reserve update; completed missions cannot be edited |
| N04 | Mission History -> Duplicate | New planned mission "<name> (Copy)" with a new ID; energy is reserved |
| N05 | Mission History -> Cancel | Status Cancelled; energy returns to the reserve |
| N06 | Type text in the search box / choose status and explorer filters | Only matching missions are listed; count text updates |
| N07 | Explorer Registry -> Put Guardian on leave, then create a Guardian mission | Rejected: "Guardian Mira is on leave and cannot be assigned." |
| N08 | Reserve lower than the requested energy | Rejected: "Not enough energy available for this mission." |
| N09 | Open Statistics | Totals, bars by status/explorer/timeline, energy report |
| N10 | Dashboard -> Recharge / Refill | Reserve increases up to 500 CU; full reserve gives an error |
| N11 | Dashboard -> Save now / Reload from file | Toast message confirms save / load |
