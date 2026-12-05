---
status: accepted
date: 2026-12-04
---

# ADR-0012: Write `ICN#` and `ics#` as `ICN` and `ics` on the command line

## Context and problem

The 1-bit icon-and-mask resource types are officially `ICN#` and `ics#`.
The `#` character is awkward where png2rez is invoked: it starts a comment
in shell scripts, CMake and Makefiles, and is a glob operator in zsh with
`extendedglob`, unless it is quoted or escaped. Forgetting the quotes
gives confusing errors, or silently passes `ICN` and drops the rest of
the line.

## Considered options

- The official names only (`-t 'ICN#'`, always quoted)
- **`ICN` and `ics`** on the command line, without `#`

## Decision

Chosen: **`-t ICN` and `-t ics`** for `ICN#` and `ics#`. The other values
of `-t` are the resource types as they are: `ICON`, `icl4`, `icl8`,
`ics4`, `ics8`. Values are case-sensitive, like resource types: `ICN`
(icon and mask) is not `ICON` (icon without mask).

The documentation, error messages and the resources themselves keep the
official names: png2rez's output is still the data of an `ICN#` or `ics#`
resource, and the `.r` file still says `data 'ICN#' (128) { ... }`.
Generated file names follow the `-t` value (for example
`myicon-ICN.bin`), so they need no quoting either.

## Consequences

- Good: no quoting or escaping in scripts, CMake or Makefiles.
- Bad: the command-line names differ from the official ones for two
  types; the help text and error messages list both
  ("`ICN` (for `ICN#`)").
- Bad: `ICN` and `ICON` are easy to confuse; the error for a wrong size
  or an unknown type says which types exist.
