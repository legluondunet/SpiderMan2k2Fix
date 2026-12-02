# Guarded data extraction

Windows x86 research milestone, not a playable fix yet.

`SpiderMan2k2Fix.exe --install-only "CD1.iso" "CD2.cue" spiderman2002` accepts explicit images in either order. The requested destination must not exist and its parent must exist. No original installer, registry change, executable modification, CD protection change or game launch occurs.

Only the observed reference executable A (SHA-256 recorded in pc-executable-variants.md) is admitted by this command. This is executable identity, not authentication of the complete original disc pair. Other profiles are recognized by `--identify-exe` but not accepted for this install-only milestone.

Uses Windows CNG SHA-256, checks duplicate files before extraction, stages into a random fresh directory on the destination volume, hashes data during copying and re-reads every extracted file, checks the executable again, then renames without replacement. On ordinary errors the staging directory is removed; process termination or filesystem failure can leave a temporary directory. No full resource allowlist or signed provenance yet. CDDA is not extracted. Explicit research-only extraction with a supplied digest exists to exercise the same data-copy engine on synthetic fixtures; it never patches or launches. No support claim for Windows/Wine runtime yet.

CI retains one Windows executable for one day. Next: test actual images, automatic source discovery and project layout/receipt, native startup and registry analysis.
