# Logging

Include `genesis/interface/log.h` for the API and `genesis/interface/log/live.h`
for live lines. The module writes leveled log entries to one or more sinks,
renders each entry through a configurable layout, nests entries inside scopes
and can keep a flight-recorder history of what was hidden.

## How it works

A log call goes through these steps:

1. **Compile-time filter.** `GENESIS_LOG_COMPILE_MASK` (default: every level)
   selects the levels compiled into a translation unit. A macro call whose
   level is outside the mask evaluates none of its arguments and leaves no
   code. The `level` argument is evaluated twice: keep it free of side effects.
2. **Display filter.** `genesis_log_settings.display` selects the levels
   written at all. A filtered call writes nothing and returns 0.
3. **Message.** The format goes through `genesis_vsformat()` (see
   [format.md](format.md)), so standard conversions and custom tags such as
   `%{UUID}` or `%{JSON}` work in messages.
4. **Layout.** The message is placed in the layout of its level (see
   [Layout elements](#layout-elements)), prefixed by the scope tree.
5. **Sinks.** The entry is written to every sink whose mask accepts its level.
   Without any sink, every level goes to stderr. Once a sink exists, levels no
   sink selects are dropped.

Every function returns 0 on success or a positive `errno` value (`EINVAL`,
`ENOMEM`, or the errno of the first failed write). Logging functions preserve
`errno`.

### Levels

The builtin levels are `GENESIS_LOG_ERROR`, `GENESIS_LOG_WARN`,
`GENESIS_LOG_INFO` and `GENESIS_LOG_DEBUG`. Levels are indices below
`GENESIS_LOG_MAX_LEVEL` (32); custom levels use `GENESIS_LOG_CUSTOM + n`.
Masks are built with `GENESIS_LOG_MASK(level)`, combined with `|`;
`GENESIS_LOG_MASK_ALL` selects every level, custom ones included.

### Settings

`genesis_log_settings` is a public workspace. Edit it freely, then call
`genesis_log_settings.apply()` (or `genesis_log_settings_apply()`): it
validates and compiles every layout once and publishes the result. Edits have
no effect until `apply()` succeeds; on failure the active configuration is
kept. Strings are borrowed until the next successful `apply()`.

| Field              | Meaning                                       | Default                    |
| ------------------ | --------------------------------------------- | -------------------------- |
| `format`           | Global layout, used by every level            | see below                  |
| `levels[i].name`   | Printed by `%{LEVEL}`; NULL prints the index  | `ERROR`, `WARN`, `INFO`, `DEBUG` |
| `levels[i].color`  | Printed by `%{COLOR}`; NULL prints nothing    | red, yellow, blue, green   |
| `levels[i].format` | Layout of this level; NULL uses `format`      | NULL                       |
| `display`          | Levels written at all                         | `GENESIS_LOG_MASK_ALL`     |
| `history`          | Entries kept by the history; 0 disables it    | 0                          |
| `history_levels`   | Levels recorded in the history                | `GENESIS_LOG_MASK_ALL`     |

The default layout is:

```text
[%{TIME}] %{COLOR}%{LEVEL}%{RESET} - %{TREE}%{MSG}
```

The first log call applies the settings if nobody did. Settings and sink
changes need external synchronization with other threads; live lines and the
history are thread-safe.

### Sinks

| Function                                        | Target                                                    |
| ----------------------------------------------- | --------------------------------------------------------- |
| `genesis_log_sink_path(path, levels)`           | File opened in append mode (created 0644), closed by the module |
| `genesis_log_sink_fd(fd, levels)`               | Caller-owned descriptor, never closed                     |
| `genesis_log_sink_callback(cb, ctx, levels)`    | Callback, once per entry, colors stripped                 |

A level may reach several sinks. Colors are emitted only on terminal sinks.
Logging from inside a sink callback is dropped on that thread.
`genesis_log_close()` removes every sink, drops the history, ends open live
lines and releases the compiled settings; call it at exit.

## Layout elements

A layout is free text with elements placed in any order. Omitted elements are
not printed. An unknown or malformed element makes `apply()` fail with
`EINVAL`.

| Element                 | Prints                                                        |
| ----------------------- | ------------------------------------------------------------- |
| `%{TIME}`               | Timestamp, `%Y-%m-%d %H:%M:%S`                                |
| `%{TIME:<strftime>}`    | Timestamp in a `strftime` format, e.g. `%{TIME:%H:%M:%S}`     |
| `%{LEVEL}`              | Level name, or its index when the name is NULL                |
| `%{FUNC}`               | Caller function                                               |
| `%{FILE}`               | Caller file                                                   |
| `%{LINE}`               | Caller line                                                   |
| `%{CODE}`               | Code given to the call (errno for the errno variants, else 0) |
| `%{ERRNO}` / `%{ERRNO:int}` | errno read when the call starts, as a number              |
| `%{ERRNO:str}` / `%{ERRNO:string}` | Its name (`ENOENT`), the number when it has none   |
| `%{ERRNO:msg}`          | Its `strerror()` text                                         |
| `%{THREAD}`             | Kernel thread id (`gettid()`)                                 |
| `%{PID}`                | Process id                                                    |
| `%{MSG}`                | The formatted message                                         |
| `%{COLOR}`              | Level color, empty on non-terminal sinks                      |
| `%{RESET}`              | Color reset, empty on non-terminal sinks                      |
| `%{TREE}`               | Nothing: kept for compatibility, the tree is a line prefix    |
| `%%`                    | A literal `%`                                                 |

Only `TIME` and `ERRNO` accept an option. `%{ERRNO}` works on every call, not
only `glog_errno()`.

### Scope tree

Inside scopes, every line starts with a `tree(1)`-like prefix placed before
the layout: `│   ` per enclosing scope, then `├── `, or `└── ` for the closing
line of a timed scope. Terminal sinks under a UTF-8 locale (`LC_ALL`,
`LC_CTYPE`, then `LANG`) use these characters; other sinks use `|   `, `|-- `
and `` `-- ``.

Continuation lines (a message containing `\n`, dump lines) print the
enclosing pipes, then `│ ` (`| `) and the line. They are printed only when the
layout contains `%{MSG}`.

## Examples

### Plain lines

```c
#include "genesis/interface/log.h"

glog(GENESIS_LOG_INFO, "listening on %d", port);
glog(GENESIS_LOG_DEBUG, "config: %{JSON}", config);
glog_code(GENESIS_LOG_WARN, status, "retrying %s", host);

if (fd < 0)
    glog_errno(GENESIS_LOG_ERROR, "open %s", path);   // "open f: No such file or directory", code errno
```

With the default layout:

```text
[2026-12-17 10:42:03] INFO - listening on 8080
[2026-12-17 10:42:03] ERROR - open f: No such file or directory
```

### Configuring layouts and levels

```c
genesis_log_settings.format = "%{TIME:%H:%M:%S} %{COLOR}%{LEVEL}%{RESET} %{MSG}";
genesis_log_settings.levels[GENESIS_LOG_DEBUG].format =
    "%{TIME:%H:%M:%S} %{LEVEL} %{FUNC} (%{FILE}:%{LINE}) %{MSG}";
genesis_log_settings.levels[GENESIS_LOG_CUSTOM] =
    (t_genesis_log_level_settings){.name = "AUDIT", .color = GENESIS_PURPLE};
genesis_log_settings.display = GENESIS_LOG_MASK_ALL & ~GENESIS_LOG_MASK(GENESIS_LOG_DEBUG);
if (genesis_log_settings.apply())
    /* layout rejected, previous configuration still active */;

glog(GENESIS_LOG_CUSTOM, "user %s logged in", name);
```

A layout like `%{LEVEL}|%{FUNC}|%{LINE}|%{MSG}` prints
`WARN|scenario_layout|7|hello 42%`. A custom level without a name prints its
index (`6` for `GENESIS_LOG_CUSTOM + 2`).

Errno elements, with the layout `%{ERRNO}|%{ERRNO:str}|%{ERRNO:msg}|%{CODE}|%{MSG}`
and `errno == ENOENT`:

```text
2|ENOENT|No such file or directory|0|x
2|ENOENT|No such file or directory|2|open f: No such file or directory
```

The first line comes from `glog(..., "x")`, the second from
`glog_errno(..., "open f")`.

### Sinks

```c
genesis_log_sink_path("app.log", GENESIS_LOG_MASK_ALL);
genesis_log_sink_fd(STDERR_FILENO, GENESIS_LOG_MASK(GENESIS_LOG_ERROR));

static void capture(void *ctx, t_genesis_log_level level, const char *entry, size_t len)
{
    (void)level;
    buffer_append(ctx, entry, len);
}
genesis_log_sink_callback(capture, &buffer, GENESIS_LOG_MASK_ALL);
...
genesis_log_close();
```

### Scopes

`glog_scope()` logs a header and nests every log of the calling thread,
callees included, until the enclosing block ends, also on `return`, `break`
or `goto`. It is a declaration: use it inside a braced block.

```c
void inner(void)
{
    glog_scope(GENESIS_LOG_INFO, "inner");
    glog(GENESIS_LOG_INFO, "b");
}

void outer(void)
{
    {
        glog_scope(GENESIS_LOG_INFO, "outer");
        glog(GENESIS_LOG_INFO, "a");
        inner();
        glog(GENESIS_LOG_INFO, "c");
    }
    glog(GENESIS_LOG_INFO, "d");
}
```

With the layout `%{MSG}` on a file:

```text
outer
|-- a
|-- inner
|   |-- b
|-- c
d
```

On a UTF-8 terminal the same output uses `├──` and `│`. A scope whose level is
hidden by `display` does not indent its children.

`glog_scope_timed()` also logs `done in <ms> ms` when the block ends, closing
the branch:

```c
{
    glog_scope_timed(GENESIS_LOG_INFO, "rebuild index");
    rebuild();
}
```

```text
rebuild index
|-- ...
`-- done in 12.408 ms
```

For a scope that does not follow a block, use the functions directly:

```c
t_genesis_log_scope scope = genesis_log_scope_begin(GENESIS_LOG_INFO,
    GENESIS_LOG_HERE, false, "batch %d", n);
...
genesis_log_scope_end(&scope);
```

Closing an outer scope also closes the inner ones left open.

### Dumps

`glog_dump()` renders data through a callback into one entry, written with a
single `write()` per sink, so it is never interleaved with other threads.

```c
static void dump_request(t_genesis_log_writer *w, const void *data)
{
    const t_request *r = data;

    genesis_log_wprint(w, "method=%s path=%s", r->method, r->path);
    genesis_log_wprint(w, "headers:");
    genesis_log_wpush(w);
    for (size_t i = 0; i < r->n_headers; i++)
        genesis_log_wprint(w, "%s: %s", r->headers[i].key, r->headers[i].value);
    genesis_log_wpop(w);
}

glog_dump(GENESIS_LOG_DEBUG, dump_request, &request, "request #%d", id);
```

With the layout `%{LEVEL} %{MSG}`:

```text
DEBUG request #3
| method=GET path=/
| headers:
|   Host: example.org
|   Accept: */*
```

A `\n` inside a message produces the same continuation lines. After the first
writer error, further `genesis_log_wprint()` calls are ignored and
`glog_dump()` returns that error.

### Live lines

Live lines are rows kept at the bottom of every terminal sink and updated in
place, like the progress lines of `docker pull`. Regular logs are printed
above the region. Non-terminal sinks only receive the opening and the final
text, as two regular entries.

```c
#include "genesis/interface/log/live.h"

t_genesis_log_live *layer;

glive(&layer, GENESIS_LOG_INFO, "%s: waiting", id);
for (int pct = 0; pct <= 100; pct += 10)
    genesis_log_live_update(layer, "%s: downloading %3d%%", id, pct);
genesis_log_live_end(layer, "%s: pull complete", id);   // NULL keeps the last text
```

A filtered or compiled-out line gets a NULL handle, which every function
accepts and ignores. Rows are cut to the terminal width; lines beyond the
terminal height are counted on a last row (`… N more`). Several threads may
own and update lines at once.

### History

The history is a flight recorder: with `history = N`, the module keeps the
last N entries whose level is in `history_levels`, including the ones hidden
by `display` or the sink masks. Each entry keeps its time, location, thread,
depth and errno, and is rendered at flush time with the layouts then active.

```c
genesis_log_settings.history = 256;
genesis_log_settings.display = GENESIS_LOG_MASK_ALL & ~GENESIS_LOG_MASK(GENESIS_LOG_DEBUG);
genesis_log_settings.apply();
...
if (failed)
    genesis_log_history_flush();   // the hidden DEBUG context, oldest first
```

`genesis_log_history_flush()` writes every entry to every sink, ignoring
`display` and sink masks; `genesis_log_history_flush_to(cb, ctx)` passes them
uncolored to a callback; `genesis_log_history_clear()` drops them. All three
clear the history. Hidden messages are still formatted when recorded: that is
the cost of the history. Compiled-out levels and live line updates are never
recorded.

### Removing levels at compile time

```sh
cc -DGENESIS_LOG_COMPILE_MASK='(GENESIS_LOG_MASK_ALL & ~GENESIS_LOG_MASK(GENESIS_LOG_DEBUG))' ...
```
