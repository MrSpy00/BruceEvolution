# NOTICE — upstream attribution

BruceEvolution is an **independent project** by **MrSpy00 / aegisSoft**
(<https://github.com/MrSpy00/BruceEvolution>). It is not a GitHub fork and
carries no fork relationship; its history is its own.

It is nevertheless **derived from** Bruce:

- Upstream: <https://github.com/BruceDevices/firmware>
- Base version: `1.17` (commit `2b6ba4d4`)
- Upstream author: **Pirata / bmorcelli** and the Bruce contributors
- Upstream license: **GNU AGPL-3.0-or-later** (see [`LICENSE`](LICENSE))

## What this means for redistribution

BruceEvolution is licensed **AGPL-3.0-or-later**, the same license as the
upstream project. If you build, flash, modify or redistribute it, the AGPL
obligations apply in full: publish the complete corresponding source, keep the
license intact, and state the changes you made. The upstream authors retain
copyright over the code that originated in Bruce.

Third-party components bundled in this tree keep their own licenses; see
[`THIRD_PARTY.md`](THIRD_PARTY.md) for the per-file attribution of the RF /
sub-GHz modules and other borrowed code.

## Changes relative to upstream 1.17

A per-file, root-cause level changelog of everything BruceEvolution changes is
kept in [`docs/BUGS-AND-OPTIMIZATIONS.md`](docs/BUGS-AND-OPTIMIZATIONS.md).
In short: two dedicated M5StickS3 environments, menu/Esc contract fixes,
pin-editor state fixes, BLE API toggle hardening, StickS3 hardware corrections,
and an internal-DRAM optimization pass.

Upstream contributions discovered while building this project are submitted as
pull requests to <https://github.com/BruceDevices/firmware> so the fixes benefit
every Bruce user, not only this distribution.
