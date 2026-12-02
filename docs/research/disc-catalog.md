# Disc catalog and installation plan

Read-only diagnostic additions:
- `--list-disc <image>`: UTF-8 TSV file paths and byte lengths, recursive ISO9660/Joliet catalog.
- `--plan-install <image1> <image2>`: identifies candidate discs by Setup/Data markers, accepts reversed input order, compares duplicate contents byte for byte and reports merged file counts and byte totals. No destination is created.

Reference supplied inventory expects 3108/37 Setup/Data files, one duplicate executable, 3144 merged files and 1200496522 bytes, if both duplicate files are identical. These counts are comparison evidence, not authentication. The expected executable SHA-256 must still be verified prior to extraction/launch. The catalog handles one extent per file and rejects malformed extents, unsafe names, case-insensitive ASCII collisions, extended attributes and interleaving. The plan deliberately rejects non-ASCII game paths until Windows case handling is implemented. No Rock Ridge/UDF or multisession support. Actual CD trees not tested yet.

Next: use this catalog for verified extraction into a fresh staging directory, validate against the known executable hash, then establish runtime startup requirements.
