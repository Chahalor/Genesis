# Pinned dependencies

`scripts/build-deps.sh` checks `dist/SHA256SUMS` and extracts these archives
without network access. They are distributed with the repository so the build
never downloads anything implicitly.

| Component | Reference | Source |
| --- | --- | --- |
| Probe | 0.2.0, commit `50a404c` | local Hexa Suite repository `Tools/Probe`, `git archive` of the commit; declarative test runner (Python, tests only, not linked into Genesis) |

Probe is extracted under `build/vendor/probe/` and used only by the tests
(`make test`, see [docs/testing.md](../docs/testing.md)); its case format is
documented in `build/vendor/probe/README.md`. Its Python requirements
(PyYAML, jsonschema) come from the system.

To update Probe, archive the new commit and replace the pinned entries:

```sh
git -C ../Tools/Probe archive --prefix=probe-<commit>/ \
    -o "$PWD/third_party/dist/genesis-probe-<commit>.tar.gz" <commit>
```

then replace the line of `dist/SHA256SUMS` (`sha256sum` of the new archive),
the `probe_version` in `scripts/build-deps.sh`, and the table above.
