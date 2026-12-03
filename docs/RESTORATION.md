# Optional restoration mods

The Mods catalog has two independent controls, both off by default:

- **SNES-style Colors** uses Asaki's USA Color Restoration 0.91.
- **Restored Bongos and Horn** uses Weario's USA Instrument Restoration 1.0.

Select your supported original USA cartridge and BIOS. Enable a restoration
in **Mods**, select its original author ZIP when prompted, and start the game.
The existing input picker remembers the path and verifies it on every launch.
The game extracts the required IPS members automatically; do not supply a
patched cartridge or separately extracted instruments or palettes.

The original cartridge and ZIPs remain read-only. No patch or restoration
payload is included in the executable or release package. Missing, changed or
unsupported archives reject activation before any loaded-image change. Both
restorations are prepared together, with overlap checks, then published through
the shared transactional cartridge plan. Saves remain separate; restart the
game after changing these startup-only selections.

## Supported inputs

| Input | Size | SHA-1 |
| --- | --- | --- |
| Color Restoration 0.91 ZIP | 7126 | `616432143b615a0d81fac8a72df0080108889602` |
| Instrument Restoration 1.0 ZIP | 6593 | `a7ead7b78e051d9ae6588d95a4069b1390e6f498` |

The color input supplies `smwcr091u.ips` (5975 bytes). The instrument input
supplies `(US)sma2_restored_bongo.ips` (4040 bytes) and
`(US)sma2_restored_horn.ips` (15 bytes). Exact member hashes are declared by the
native integration; other revisions or repacked archives are rejected.

## Credits and source builds

Palette data: Asaki's [Color Restoration 0.91](https://www.romhacking.net/hacks/470/).
Instrument data: Weario's [Instrument Restoration 1.0](https://www.romhacking.net/hacks/4411/).
The original notices remain in the player-supplied ZIPs. The integration code
retains its own license; no third-party payload is redistributed.

Source builds use the ordinary shared engine command with the original game
and BIOS. Restoration archives are runtime inputs, not CMake/build inputs.
No generated payload header or extracted archive content is committed.
