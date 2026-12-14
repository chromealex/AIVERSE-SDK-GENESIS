# C14 · Morphospace stage 1 · R4.1

Paired audit complete. Candidate rejected before grid construction.

- SDK base 804d1c000cb5558a358d952dff3ab2ce5443309e
- Registration 8de8111d0e9497342fcc196d8de2b2c636d3e074
- Early API 6c786524a1a65398a3310d96830baca6125e0f86
- Tested implementation and results 59de6b48ae4f58bf81c69142dc11ff7f16c825a8
- R4 control 35cca8e9a265993a49dbd00c06dfd8561cc1a9f1
- C23 candidate ec5ac98b4d31b9bdbfe4378d46efd68fd245f6f9
- Freeze 25818cdad49175161173401d4ef7d0563a60438e
- Schedule archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e
- C17 control bda7859106a0f020097fa3c33a6b0bb14e8e5abf
- C17 package checked at 3ff859761abb1805078618416ae70604300af73c
- C23 aggregate cross-check 76d310e6da2db7ac3387cb7a40bd3809a6cf519e

## Reproduction

From SDK root with Python 3.10.22, pinned Git objects including the
C23 manifest dependencies and a writable external BUILD_ROOT, run

    sh research/ms10q-r41-c14/verify.sh

Consumer check passed at engine c5e0fffd57dd87bfadba64f05ce50342fc02ab11.
Catalog search found no matching offline tool. Five unit tests passed,
including loss, altered testimony, substitution, premature grid entry,
reordering, invalid field values, tangency and separation. Two processes
per path with hash seeds 1 and 2 agreed byte for byte. Repeat verification
returned 0 and matched results.json. This tests reproduction of failure.
For C17 logs run python3 -B research/ms10q-r41-c14/compare.py OLD NEW
with two six.py JSON files. Exit 1 indicates regression or incomplete
acceptance, 2 invalid evidence. Raw geometric witness verification runs
in worker.py, since logs alone carry only digests.

## Observations

Staged the C23 control with all 17 pins and then its five locked
replacements in isolated temporary directories. No C14 runtime file is
listed in the generator manifest. Compared all six jobs across both
trial seeds, checked plan hashes against the archived grid, matched
vector, slots, cap and prepared primitives, and reproduced the canonical
C17 control digest. Each input and directed edge contributes to the
joint digest. The report retains grouped outcomes without identities.

Of 109 directed links, 92 retained identical witness hashes and eight
of 17 unknowns acquired strict interior evidence across four jobs.
No losses, no established gaps. Nine remain unknown. Both versions
stopped at contact unknown on six of six inputs. Zero reached the
grid, extraction or attribution. Zero exports and zero acceptances.
No decoded validation, physical seam or mode parity can be inferred.
No full package rerun or changes to the generator, E2 or S1.1.

Next step for C17 is comparing its candidate log against the canonical
candidate_binding in results.json. Only the control was present in the
checked package. Further work on unresolved contacts needs a separate
decision before another real candidate trial.
