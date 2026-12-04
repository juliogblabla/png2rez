---
status: accepted
date: 2026-12-04
---

# ADR-0001: Record decisions as ADRs

## Context and problem

png2rez is meant to be integrated into Retro68 later. Whoever reviews it
then (the Retro68 maintainers, and the author months from now) needs to see
why it was built the way it was, not just how. Design decisions are often
made in conversation, including with AI assistants, and are lost unless
written down.

## Considered options

- One design document with a decisions section
- Architecture Decision Records in MADR format, one file per decision
- Commit messages only

## Decision

Chosen: **ADRs in MADR format** in `docs/adr/`, numbered, one decision per
file, recorded as the decisions are made. `docs/DESIGN.md` keeps the
overview and architecture and links here. A changed decision gets a new ADR
that supersedes the old one (the old file stays, with its status updated).

This is the same practice as in the author's piscsi-client-mac project.

## Consequences

- Good: each decision has its context, options and reasons in one place.
- Good: MADR is a widely used template ([adr.github.io/madr](https://adr.github.io/madr)).
- Bad: one more thing to keep up to date (CLAUDE.md asks AI sessions to do it).
