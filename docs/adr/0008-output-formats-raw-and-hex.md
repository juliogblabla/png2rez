---
status: accepted
date: 2026-12-04
---

# ADR-0008: Output formats: raw (default) and hex

## Context and problem

The converted data is used in two ways: by the build, which includes it
into a `.r` file automatically, and by people, who may want to convert an
icon once and paste it into a `.r` file without changing their build.

## Considered options

- **raw**: exactly the bytes of the resource, nothing else
- **hex**: Rez hexadecimal strings (`$"FFFF 0000 ..."`), ready to paste
  into a `data` statement
- A complete Rez `data` statement (would need the resource ID, which
  png2rez doesn't own: [ADR-0003](0003-one-resource-per-run-cli.md))

## Decision

Chosen: **`-f raw` (the default) and `-f hex`.** Raw is what the build
uses ([ADR-0009](0009-include-with-rez-read-function.md)).

The hex format is Rez string literals of the bytes in hexadecimal, laid
out like DeRez's output, so it looks familiar and pastes straight into a
`data` statement: one `$"..."` literal per line, 16 bytes per line, in
groups of 2 bytes (4 hex digits), upper case, indented by a tab:

```
	$"0001 8000 0002 4000 0004 2000 0008 1000"
	$"0010 0800 0020 0400 0040 0200 0080 0100"
```

DeRez's `/* ... */` comment column, which shows the bytes as text, is left
out: it means nothing for pixel data. png2rez writes only the literals,
not the `data 'TYPE' (ID) {` line around them.

## Consequences

- Good: the build path has no parsing or escaping at all.
- Good: hex makes png2rez useful without any build integration.
- Bad: two formats to test (both are simple).
