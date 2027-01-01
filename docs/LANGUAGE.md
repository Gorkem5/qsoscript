# The rules language

A rules file describes how one contest is scored. Comments start with `#`.
Statements end at a newline (or `;`). Newlines inside `( )` and `[ ]` are ignored.

## Declarations

```
contest "Frostbite Sprint"        # name shown in the report
exchange rst qth                  # fields each side sends after the callsign
dupe call band mode               # what makes two QSOs the same (default: call band)
let home_qth = "CT"               # constant, may use earlier constants only
points { ... }                    # runs once per QSO, see below
multiplier qth per band = rcvd_qth
bonus "five bands" = 100 when bands >= 5
total qso_points * mults + bonus_points
```

* `exchange` decides how QSO lines are split. Each side sends these fields, so a
  QSO line needs `6 + 2 * fields` columns (one extra column for a transmitter id
  is tolerated).
* `multiplier NAME [per band|per mode|per all] = EXPR` — the expression is
  evaluated for every QSO that counts. Empty string (or `false`) means "no
  multiplier from this QSO". Each distinct value is credited once per scope;
  the default scope is `all` (once for the whole contest).
* `bonus` is added once if the optional `when` condition holds.
* Without `total` the score is `qso_points + bonus_points`, or
  `qso_points * mults + bonus_points` when at least one multiplier is declared.
* With no `points` block every valid QSO is worth 1 point.

## The points block

```
points {
  let base = 2
  if mode == "cw" {
    base += 1
  } elif mode == "phone" {
    base += 0
  } else {
    base = 1
  }
  reject "no serial number" when rcvd_serial == ""
  points = base
}
```

* `points` starts at 0 for each QSO; set it with `=`, `+=`, `-=`, `*=`, `/=`.
* `let` creates a variable. Only `let` variables and `points` can be assigned.
  A `let` inside an `if` branch is not visible after it.
* `reject "reason"` (optionally `when EXPR`) throws the QSO out: 0 points, no
  multipliers, and it does not make later QSOs dupes.
* `elif` / `else` must be on the same line as the closing `}`.

## Values and operators

Numbers, strings (`"cw"`), booleans (`true`/`false`) and lists (`[1, 2]`).
Band names can be written bare: `20m`, `160m`, `70cm` are strings.

`+ - * / %`, `== != < <= > >=`, `and or not`, `in` / `not in` (list membership
or substring). A string that looks like a number compares equal to that number
(`rcvd_rst == 599`), since exchange fields come out of the log as text.

## Variables in the points block and multipliers

| name | meaning |
| --- | --- |
| `call`, `mycall`, `callsign` | their call, your call on the QSO line, header CALLSIGN |
| `band`, `mode`, `freq` | `20m` ...; `cw` `phone` `fm` `rtty` `digital`; kHz |
| `date`, `time`, `hour` | `2027-01-01`, `1230`, `12` |
| `minute` | minutes since the first QSO in the log |
| `qso_no` | position of the QSO among the `QSO:` lines |
| `sent_<field>`, `rcvd_<field>` | exchange fields, e.g. `rcvd_qth` |
| `prefix` | WPX-style prefix of `call`, portable calls handled |
| `dxcc`, `continent` | from the built-in prefix table ("" if unknown) |
| `mydxcc`, `mycontinent` | same for `mycall` |

## Variables in `bonus` and `total`

`qso_points`, `qsos` (valid QSOs), `dupes`, `rejected`, `malformed`, `mults`,
`mult_<name>` (count per multiplier), `bands`, `modes` (distinct ones worked),
`bonus_points`, `callsign`, plus your constants.

## Functions

`upper lower len int abs min max round substr(s, start[, n]) startswith str`
`prefix(call) dxcc(call) continent(call)` and `choose(cond, a, b)` (both
branches are evaluated).
