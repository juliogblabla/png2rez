# png2rez

Convert PNG images into icon resources compiled into classic Macintosh
applications. Integrated with [Retro68](https://github.com/autc04/Retro68).

Edit your icons with modern tools, commit the PNG files into your
repository, and convert them seamlessly as part of your build into `ICON`,
`ICN#`, `ics#`, `icl4`, `icl8`, `ics4` and `ics8` resources. Colors are
remapped to the Mac's default 16-color and 256-color palettes.

## Status

Early development: the repository is set up, the tool is not written yet.
See [CHANGELOG.md](CHANGELOG.md).

## Documentation

- [docs/DESIGN.md](docs/DESIGN.md): overview, architecture and development
  log.
- [docs/adr/](docs/adr/README.md): architecture decision records, the
  reasons behind each design choice.

## License

png2rez is free software, licensed under the
[GNU General Public License, version 3 or later](LICENSE), the same license
as Retro68 (see [ADR-0002](docs/adr/0002-license-gpl-3.0-or-later.md)).

The resource files that png2rez generates from your images are yours: the
license does not apply to them or to the applications that use them.

Copyright © 2026 Julio Gerchman.
