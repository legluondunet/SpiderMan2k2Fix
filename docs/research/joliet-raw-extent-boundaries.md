# Understated declared ISO volume size on STM discs

Observed after zero-sequence fix (commit 88b9e1e):

- CD1 Setup/Data/data/audio/AMBIENT/airvent_amb.wav: start 308575, bytes 1210966, end exclusive 309167, declared volume 308799. Earlier measured raw data track length 309295 sectors. File fits the track.
- CD2 Setup/Data/movies/HEIST.bik: start 316699, bytes 30249188, end exclusive 331470, declared volume 331410. Actual data track boundary still needs real-media validation.

The declared ISO volume length is not sufficient to describe these file extents. Allow a regular file beyond that declared limit only for raw MODE1/2352 Joliet catalogs with compatible local-volume descriptors and observed zero sequence records, and only if the full extent fits inside the data track as determined by the CUE. Validate every sector in the overrun using the existing raw MODE1 header/read check. All file sectors are read again during hashing/extraction. No directory extent, track boundary, audio track, normal ISO extent or invalid raw header exception. Report accepted overrun counts and maximum exclusive end. This is a conservative compatibility heuristic, not evidence that the actual contents are pristine. Do not edit the images. Full reference media hashes remain necessary. Synthetic tests include valid overrun, cooked ISO rejection, missing data, bad raw headers, audio boundary, ordinary strict metadata and directory rejection. No changes to the installation hash/inventory gate.
