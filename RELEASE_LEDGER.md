# Requirement ledger — MabiPro Cooking Ruler v1.0

Canonical source: the verified v1.0 release package; repository ExtensionMuncher/MabiPro-Cooking.
Scope: upload current v1.0, README, release notes, and release assets; no update checker changes.

| ID | Requirement and source | Acceptance criterion | Status | Evidence |
|---|---|---|---|---|
| R01 | Upload existing v1.0 source | Repository matches packaged source and data | pending | src/, data/ |
| R02 | README | Installation, usage, evidence, security and build limitations | verified | README.md |
| R03 | Release notes | Features, test results and limitations; v1.0 | verified | RELEASE_NOTES.md |
| R04 | Exact build assets | Original exe and ZIP checksums preserved | pending | RELEASE_NOTES.md |
| R05 | Defer updater until requested | No networking or updater change in v1.0 | deferred-by-user | User paused updater; v1.0 unchanged |
| R06 | Regression and source/build parity | Existing test results and deterministic build preserved | verified | VERIFICATION.txt, source files |
| R07 | Actual Windows and live game | Native GUI and game behavior proven | implemented-unverified | No Windows/Wine or MabiPro runtime available |

## Verification
Exact v1.0 local package, source and data verified against archive; remote sync and release asset verification are recorded after deployment.
