# Roadmap

## 1.0 baseline

The first stable release is focused on the verified US English PC 1.3 edition. The integrated launch profile includes the accepted installer, graphics/menu improvements, animated character shadows, modern input and controller vibration, loading-screen settings, and PNG screenshot confirmation.

Keep the supported installation deterministic, the original game data intact, the launcher portable, and logging disabled by default. Apply version-dependent fixes only to authenticated input. No original proprietary game files are distributed.

## Future major milestones

1. **Additional PC editions.** Inventory and authenticate original regional discs, media and executables. Determine whether each needs a dedicated compatible engine profile or can safely share the verified US 1.3 baseline. Do not silently mix editions.
2. **Additional languages.** Preserve original translations, voices, menus and subtitles from the user's matching local media. Validate localization and game progression separately.
3. **Xbox-exclusive bonus content.** Research optional import of the extra Kraven missions and other Xbox bonuses from legally supplied local media ([#3](https://github.com/legluondunet/SpiderMan2k2Fix/issues/3)). Verify compatibility, progression, unlocks and localization. No proprietary assets are distributed.

## Known issues and maintenance

- Residual lateral scenery pop-in at high/ultrawide resolutions is tracked in [#18](https://github.com/legluondunet/SpiderMan2k2Fix/issues/18). It is not a 1.0 release blocker.
- Investigate nonzero native process exit codes independently from confirmed normal visible closure; do not mask crashes.
- Address reproducible compatibility problems reported by users. Continue targeted native Windows and Wine checks as needed, without claiming exhaustive support.

Historical decisions, discarded experiments and research details remain available in [the pre-1.0 roadmap](https://github.com/legluondunet/SpiderMan2k2Fix/blob/ce2f4e15a25df09ac8c3c2299e72975e9855e85b/docs/ROADMAP.md) and the [research notes](research/).
