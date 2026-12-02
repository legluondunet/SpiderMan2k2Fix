# PC executable variants — 2026-12-02

User-supplied filenames are labels only; regional provenance and original-disc status are not authenticated. No proprietary executable bytes are committed.

| Research ID | Supplied labels | Bytes | SHA-256 | PE COFF timestamp (UTC) | Entry RVA |
|---|---|---:|---|---|---|
| PC-20020410-A | USA, EN, earlier SpiderMan.exe and SpiderMan(1).exe | 5660672 | 9bb50a9810798e3a2e83d659852ff578241dcc8e25941a7331a1290c51a60a38 | 2002-04-10 21:02:27 | 0x00471738 |
| PC-20020508-B | FR | 6859662 | 5d0e4cca4d83c330dd3381eccd4f026acedcc88ef10e21c3fde7e62f2524b5cd | 2002-05-08 23:16:51 | 0x014EB056 |
| PC-20020509-C | FR2 | 5529600 | b5c92cf22571feb00186e966d0d0062e8d4cd8e8b1439c2a0c83404ffca1c126 | 2002-05-09 21:37:16 | 0x0045BF78 |

All are PE32, preferred base 0x00400000, Microsoft linker version 6.0; version resource 1.0.0.1, en-US (1033), internal name steel_debug. Resource language alone does not establish game language or geographic edition.

A has seven sections, no overlay, no detected SafeDisc signature, English Disc 2 prompt and five localization filename references (English/French/German/Spanish/Pig Latin). The USA/EN labels are byte-identical to the previous baseline.

B has eight sections including stxt774 and stxt371, entry in stxt371, overlay 1297294 bytes, recognized SafeDisc product signature and version triple 2,60,52 (SafeDisc 2.60.052). C has six sections, no overlay and no detected SafeDisc signature; the first five section RVAs match B. B/C .text raw size 0x47d000, .data raw size 0x51000. Their relationship is plausible but not authenticated; do not assume C is an official release or a byte-equivalent unwrapped B. C contains a French Disc 2 prompt and French localization filename; the other four language filename references from A were not found. Both A and C expose Kraven-specific strings and Direct3D 8 imports. No runtime tests.

Do not apply A-specific addresses to B/C. Keep regional disc identity separate from executable identity. Identify actual original disc-pair labels, volume IDs, file inventories and hashes, including executable on each disc, and compare against documented pressings before claiming edition support. Evaluate provenance of any official update separately. Initial target remains A until validated.

SafeDisc version identification reference: https://www.gravure-news.com/article/identification-manuelle-des-protections-2-2.php
