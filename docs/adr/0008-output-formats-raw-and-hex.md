---
status: proposed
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
uses ([ADR-0009](0009-include-with-rez-read-function.md)); hex lines are
formatted like DeRez output so they look familiar.

## Consequences

- Good: the build path has no parsing or escaping at all.
- Good: hex makes png2rez useful without any build integration.
- Bad: two formats to test (both are simple).
