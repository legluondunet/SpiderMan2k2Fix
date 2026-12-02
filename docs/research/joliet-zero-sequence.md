# Joliet zero sequence compatibility

Actual maintainer report: STM_Disk1.cue, root dot directory record at LBA 23, offset 0; flags=2; attribute, unit and gap counts zero; both volume sequence fields zero. The origin of the nonstandard metadata (mastering or image conversion) remains unknown.

Accept both zero sequence values in Joliet dot entries (not used as file sources). For ordinary entries accept zero only when both primary and selected Joliet descriptors explicitly declare volume set size and sequence number 1. Reject disagreement between endian copies, sequence >1, extended attributes, interleaving, multi-extent files and invalid extents as before. Log count of accepted zero-sequence records. No original media is changed. Synthetic regression cases include raw CUE, ordinary zero sequences with and without single-volume declarations, multivolume declarations, mismatched sequence copies and extended attributes. Real media validation remains pending.
