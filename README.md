# qsoscript

A small scoring-rules language for amateur radio contest logs. You describe how
a contest is scored in a `.rules` file (points per QSO, multipliers, dupes,
bonuses) and `qsoscript` runs that over a Cabrillo log and tells you what you
got and why. Handy for checking a log before you send it in, or for trying out
the rules of a contest that no logger supports.

It is a tree-walking interpreter in about 2000 lines of C++17, no dependencies.

## Build

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build

Needs CMake 3.16+ and a C++17 compiler. The binary ends up at `build/qsoscript`.

## Usage

    qsoscript run <rules> <log.cbr> [-v] [--csv out.csv]
    qsoscript explain <rules> <log.cbr> <qso-number>
    qsoscript check <rules>

* `run` prints the report: QSO counts, a per-band table, multipliers, bonuses,
  the QSOs that did not count and why, and the final score. `-v` lists every
  non-counting QSO instead of the first 15. `--csv` also writes one row per QSO.
* `explain` shows the variables one QSO had and every `if`, assignment and
  `reject` that fired for it.
* `check` looks at a rules file without a log and reports unknown variables
  (with "did you mean"), unknown functions and bad assignments.

## Example

`examples/frostbite.rules` is a made-up CW/phone sprint:

```
contest "Frostbite Sprint"
exchange rst qth
dupe call band mode

let home_qth = "CT"

points {
  if mode == "cw" {
    points = 2
  } else {
    points = 1
  }
  if band in [160m, 80m] {
    points += 1
  }
  if rcvd_qth == home_qth {
    points = 0
  }
  reject "phone RST must be two digits" when mode == "phone" and len(rcvd_rst) != 2
}

multiplier qth per band = rcvd_qth
bonus "five bands or more" = 100 when bands >= 5
total qso_points * mults + bonus_points
```

    $ build/qsoscript run examples/frostbite.rules examples/frostbite.cbr
    Contest:    Frostbite Sprint
    Callsign:   W1AW
    QSO lines:  15  (valid 11, dupes 2, rejected 1, malformed 1)

    Band     QSOs   Points  Mults
    160m        1        3      1
    80m         2        5      2
    40m         2        4      2
    20m         3        5      2
    15m         2        2      2
    10m         1        2      1
    total      11       21     10
    ...
    FINAL SCORE:  310

`examples/winter-dx.rules` shows the DXCC/continent/prefix variables and a
WPX-style prefix multiplier.

The language itself is described in [docs/LANGUAGE.md](docs/LANGUAGE.md).

## Known limitations

* The callsign table is a hand-made list of about 60 entities, not `cty.dat`.
  Unknown prefixes give an empty `dxcc`/`continent`. All of Russia is "EU".
* Only Cabrillo 3.0 QSO lines; the number of exchange columns comes from the
  `exchange` line, so one rules file = one contest format. No ADIF.
* Dupes compare the call as logged (`K1ABC` and `K1ABC/P` differ).
* `elif`/`else` must be on the same line as the closing brace.
* No checking of log header categories, time limits or off-time rules (you can
  do some of that with `minute`, but there is no "last band change" variable).
* Numbers are doubles; there is no rounding of the final score.

## License

MIT
