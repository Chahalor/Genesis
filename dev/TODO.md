# GENESIS: TODO
## files
### JSON
- [x] empty array/object should represented has closed bracer/braket ([] and {})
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

- [x] multiple array without variable name lose they data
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