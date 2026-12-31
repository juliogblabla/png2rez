# Retro68's ResourceFiles library

Copied, unmodified, from the `ResourceFiles` directory of
[Retro68](https://github.com/autc04/Retro68) (from the author's fork at
commit `b60aefc7c0`, 2026-12-28): `ResourceFile`, `ResourceFork`,
`ResType` and `BinaryIO`. rez2png uses them to read files with a resource
fork ([ADR-0016](../../docs/adr/0016-rez2png-extract-icons.md)).

Copyright 2014 Wolfgang Thaller and Retro68's contributors. Licensed under
the GNU General Public License, version 3 or later, like png2rez: see
[LICENSE](../../LICENSE).

Don't edit these files. To update them, copy the eight files again from a
newer Retro68, build, run the tests, and change the commit above. They need
`boost::filesystem` and Retro68's `libhfs`.
