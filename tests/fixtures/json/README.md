# JSON parsing corpus

`corpus/` contains all 318 unmodified `test_parsing` fixtures from
[JSONTestSuite revision 1ef36fa0](https://github.com/nst/JSONTestSuite/tree/1ef36fa01286573e846ac449e8683f8833c5b26a/test_parsing).
The upstream MIT [licence](LICENSE) is retained. [SHA256SUMS](SHA256SUMS) records
every filename and input hash; the Panackelty runner verifies the complete inventory.
Git attributes preserve raw bytes and intentional whitespace. File modes are
normalised to non-executable fixtures.

The runner applies `stdlib/json` defaults after checked UTF-8 decoding. Every
case has an asserted outcome; none are silently skipped:

- All `n_` cases are rejected.
- All `y_` cases are accepted except `y_object_duplicated_key.json` and
  `y_object_duplicated_key_and_value.json`. The API deliberately rejects duplicate
  keys, including identical values. This is a documented stricter policy, not a
  claim that those inputs violate JSON grammar.
- Four `i_` cases are accepted: `i_number_double_huge_neg_exp.json`,
  `i_number_too_big_neg_int.json`, `i_number_too_big_pos_int.json`, and
  `i_number_very_big_negative_int.json`. Their exact values fit the configured bounds.
- The other 31 `i_` cases are rejected: invalid Unicode/encoding, a leading BOM,
  excessive nesting or numeric exponents beyond the configured magnitude limit.

`tests/json_corpus.panack` runs through the public CLI in source and verified v10.
Its `--wrong` mode reverses the empty-array expectation and must produce exactly
one failure. `--inventory` emits the retained fixture hashes. No Python upstream
runner or JavaScript generator is used.

The 88 focused checks additionally assert exact values, source offsets, decoded
key equality, maximum supported nesting, independent calls and boundary limits.
The file-inspection fixture verifies complete output, malformed input and invalid
UTF-8 in both execution modes. Tests distinguish parsing from domain validation;
typed decoding remains explicit. An additional 32 encoder checks cover exact finite
decimals, recurring-fraction rejection, byte/depth/value/digit limits, duplicate
names, all ASCII controls and long mixed Unicode/escaped runs. They run in source,
saved v10 and relocated installations; no encoder coverage percentage is claimed.
