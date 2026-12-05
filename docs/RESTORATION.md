# Optional restoration mods

The Mods catalog has two independent controls, both off by default:

- **SNES-style Colors** uses Asaki's USA Color Restoration 0.91.
- **Restored Bongos and Horn** uses Weario's USA Instrument Restoration 1.0.

Select your supported original USA cartridge and BIOS. Enable either
restoration in **Mods** before Play. The required patch files are included
and loaded automatically; no patch download, ZIP picker or extracted-data
selection is needed. Turning both controls off uses the original colors and
instruments. Restart the game after changing these startup-only selections.

The original cartridge remains read-only. The unchanged author patch files
are separate runtime data under `restoration/`, never compiled into the
executable. Missing or changed files reject activation before any loaded-image
change. Both restorations are prepared together, with overlap checks, then
published through the shared transactional cartridge plan. Saves remain separate.

## Included files and exact checks

| File | Size | SHA-1 |
| --- | --- | --- |
| `color/smwcr091u.ips` | 5975 | `984f5bd9c612e567a4b5412927b64ab65b9e2d48` |
| `instruments/(US)sma2_restored_bongo.ips` | 4040 | `b83352df126919706e3618ba4976471a32c5fc99` |
| `instruments/(US)sma2_restored_horn.ips` | 15 | `96480df7633dd760dd47efe08470867fcc209482` |

Paths above are relative to `restoration/`. Each file is byte-for-byte the USA
member of its original author ZIP. Exact names, sizes and SHA-1 hashes remain
checked before the shared guarded IPS application. Other revisions are not
substituted. The original archive readmes are included unchanged alongside
the respective patch files as `original-readme.txt`.

## Credits and source builds

Color restoration: **Asaki**, [Color Restoration 0.91](https://www.romhacking.net/hacks/470/).
Instrument restoration: **Weario**, [Instrument Restoration 1.0](https://www.romhacking.net/hacks/4411/).
See [the packaged credits and original notices](../restoration/README.md).
The author data retains its own notices; the integration-code license does
not relicense it.

Source builds need only the supported original game and BIOS. The three
unchanged IPS files and notices are committed, and `release.json` declares
`restoration/` as runtime data. The shared engine build and packager stage it
automatically; no external restoration archive or generated payload header
is a build input.
