# Native launch baseline restored after endpoint security alert

On 2026-12-02 the maintainer reported SentinelOne quarantining SpiderMan2k2Fix.exe after commit 134da86 introduced a temporary startup debugger, a process-memory entrypoint breakpoint and remote runtime initialization. A screenshot also showed a separate CyberGladiatorsFix process alert. The exact detection rule and whether either alert is a false positive are not established. The prior 6e06bd0 native-launch baseline was validated on Windows with CD2 mounted, exit code 0, and no alert reported for that test.

Comparison of repository sources:
- SpiderMan2k1Fix, docs/unified/README.md and installer/unified_import_alias.c: documented PE import alias in suspended process; process-memory writes. 
- CrimsonSkiesFix, CrimsonSkiesFix/installer/README-import-alias.md: documented experimental import alias, suspended child and native loader; this document alone does not establish current release behavior.
- Rayman2Fix, src/launcher/runtime_inject.cpp: remote-thread initialization code exists; presence in the repository does not establish that it is active in every current launch path.
These observations do not identify the cause of the SentinelOne verdict. Other projects are not changed.

Restore the complete source tree of 6e06bd0, retaining a normal Git history and this incident record. Remove the experimental in-process loading, debugger and remote initialization code, not conceal it or change its signature. The restored baseline installs the bundled minimal DLL, checks ABI only in the launcher, and starts the original verified game normally with its existing CD requirement. Runtime log remains unimplemented. No attempt to circumvent endpoint protection, modify its configuration or reuse quarantined files. Do not publish a release or resume testing on a managed endpoint until the administrator/vendor has reviewed the incident and authorized testing. Future runtime design must be reviewed independently for correctness and compatibility.
