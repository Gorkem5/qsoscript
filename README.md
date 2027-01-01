# qsoscript

A small scoring-rules language for amateur radio contest logs. You describe how
a contest is scored in a `.rules` file (points per QSO, multipliers, dupes,
bonuses) and `qsoscript` runs that over a Cabrillo log and tells you what you
got and why.

Work in progress.

## Build

    cmake -S . -B build
    cmake --build build
