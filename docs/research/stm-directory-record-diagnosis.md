# STM_Disk1 directory record diagnosis

Maintainer successfully read STM_Disk1.cue: raw MODE1/2352, start 0, 309295 sectors, zero audio tracks, Joliet, 308799 declared volume blocks, root extent 23, root bytes 478. --list-disc failed with the earlier combined "Unsupported extended, interleaved or multi-extent file" message.

The condition also checked volume sequence number (both endian representations must match and equal 1). The actual offending field is not established by the old message. This revision splits the causes and reports the entry path, directory LBA, record offset, extended attribute block count, flags, file unit and interleave gap sizes, and both sequence values. No extraction checks are relaxed. Synthetic tests cover all five diagnostic cases. Re-run --list-disc STM_Disk1.cue or --install-only with this build; the new error is sufficient to determine the appropriate targeted compatibility fix. The original BIN is not available here.
