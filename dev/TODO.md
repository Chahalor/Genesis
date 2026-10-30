# GENESIS: TODO
## files
### JSON
 - [] empty array/object should represented has closed bracer/braket ([] and {})

- [ ] Escape JSON keys and string values during serialization (`json_stringify` / `json_dump`).
  - Found during mdcheck integration (2026-10-29): `_json_string_add` in `src/lib/files/json/_internal_/_write.c` copies strings between quotes without escaping quotes, backslashes or control characters, producing invalid JSON.
  - Example: the value `Fichier "test.md" absent` must serialize as `"Fichier \"test.md\" absent"`.
  - Acceptance: regression tests for keys and values containing quotes, backslashes, newlines, tabs and other U+0000–U+001F characters supported by the string API; check compact and pretty output with an independent JSON parser and verify the original values are preserved.

- [ ] Propagate allocation failures throughout JSON serialization and discard incomplete output.
  - In `src/lib/files/json/_internal_/_write.c`, `_json_string_add` returns an error when buffer growth fails, but the tree/pretty writers ignore that return value; `_json_stringify` can therefore return incomplete output without reporting the growth failure.
  - Acceptance: propagate the first allocation error to the public API, free partial buffers and return failure rather than a partial success; `json_dump` must not emit a partial document or placeholder after serialization failure.
  - Add allocation-failure injection tests covering initial allocation, buffer growth and pretty-print storage; verify error reporting, absence of partial output and leak-free cleanup.

### toml
- [ ] nested named array are not counted as array but has string (so two or more nested array are lost)
```toml
array = [
	d = [
		bob,
		f = [tkt]
	],
	hello
]
> array = ["d = [\nbob", "f = [tkt]\n]", "hello"]
```

- [ ] multiple array without variable name lose they data
```toml
array = [
	[
		bob,
		[tkt]
	],
	hello
]
> array = [[], [], "hello"]
```

- [ ] toml error display is too long and does not display correcly error appening in multi line array
```toml
dependencies = [
	memory,
	"
]
```
output
```
┌┤Error: Unterminated TOML string (dev/config.toml:9:16)
│ dependencies
│                ─┬─
└─────────────────┘
```
