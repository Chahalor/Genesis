/**
 * @file json.c
 * @brief Control program for files/json (tree copy through json_set_*,
 * traversal with json_foreach).
 */

/* ----| Headers    |----- */
	/* Standard */
#include <stdlib.h>
#include <string.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/files/json.h"
#include "genesis/memory.h"
#include "genesis/core/setting/setting.h"

/* ----| Internals  |----- */

/** @brief Blocks obtained minus blocks released through G_SETTINGS. */
static long	g_live;
/** @brief Allocations still allowed to succeed; negative means unlimited. */
static long	g_budget = -1;

static void	*counted_alloc(
	size_t	size
)
{
	void	*ptr;

	if (g_budget == 0)
		return (NULL);
	if (g_budget > 0)
		g_budget--;
	ptr = malloc(size);
	if (ptr)
		g_live++;
	return (ptr);
}

static void	counted_free(
	void	*ptr
)
{
	if (ptr)
		g_live--;
	free(ptr);
}

/**
 * @brief Copy a parsed value into field "a" through json_set_obj or
 * json_set_array.
 * @details argv[0]: obj | array; argv[1]: JSON text of the value; argv[2]
 * (optional): initial document, {"a": null} by default. Prints
 * the status, the compact stringified document and the blocks still
 * allocated once both trees are unloaded (the exit-time mem_free_all would
 * hide them from Valgrind). A first mem_alloc/mem_free pair sets up the
 * memory manager before counting starts.
 */
static int	scenario_set(
	int		argc,
	char	**argv
)
{
	JSON	*doc;
	JSON	*value;
	char	*text;

	if (argc != 2 && argc != 3)
		return (2);
	G_SETTINGS.allocator.alloc = counted_alloc;
	G_SETTINGS.allocator.free = counted_free;
	mem_free(mem_alloc(1));
	g_live = 0;
	doc = json_load_str(argc == 3 ? argv[2] : "{\"a\": null}");
	value = json_load_str(argv[1]);
	if (!doc || !value)
		return (2);
	ctl_begin();
	if (strcmp(argv[0], "obj") == 0)
		ctl_int("status", json_set_obj(doc, "a", value));
	else
		ctl_int("status", json_set_array(doc, "a", value));
	text = json_stringify(doc, 0);
	ctl_str("document", text);
	mem_free(text);
	json_unload(value);
	json_unload(doc);
	ctl_int("leaked_blocks", g_live);
	ctl_end();
	return (0);
}

/** @brief Run json_set_obj or json_set_array on fresh trees under a budget. */
static int	set_with_budget(
	const char	*kind,
	const char	*text,
	const char	*initial,
	long		budget,
	char		**before,
	char		**result
)
{
	JSON	*doc;
	JSON	*value;
	int		status;

	doc = json_load_str(initial);
	value = json_load_str(text);
	if (!doc || !value)
		return (-1);
	*before = json_stringify(doc, 0);
	g_budget = budget;
	if (strcmp(kind, "obj") == 0)
		status = json_set_obj(doc, "a", value);
	else
		status = json_set_array(doc, "a", value);
	g_budget = -1;
	*result = json_stringify(doc, 0);
	json_unload(value);
	json_unload(doc);
	return (status);
}

/**
 * @brief Fail the n-th allocation of a json_set_* copy, for n = 0, 1, ...
 * until the copy succeeds.
 * @details argv[0]: obj | array; argv[1]: JSON text of the value; argv[2]
 * (optional): initial document, {"a": null} by default. Every failing run
 * must report an error, leave the document unchanged and free everything;
 * the first run that succeeds prints its document.
 */
static int	scenario_set_alloc_failures(
	int		argc,
	char	**argv
)
{
	char	*before;
	char	*text;
	long	budget;
	char	*document;
	int		status;
	int		clean;
	int		atomic;

	if (argc != 2 && argc != 3)
		return (2);
	G_SETTINGS.allocator.alloc = counted_alloc;
	G_SETTINGS.allocator.free = counted_free;
	mem_free(mem_alloc(1));
	clean = 1;
	atomic = 1;
	budget = 0;
	document = NULL;
	do
	{
		g_live = 0;
		before = NULL;
		text = NULL;
		status = set_with_budget(argv[0], argv[1],
				argc == 3 ? argv[2] : "{\"a\": null}", budget, &before, &text);
		if (status == -1)
			return (2);
		if (status == 0 && text)
			document = strdup(text);
		else if (!before || !text || strcmp(before, text) != 0)
			atomic = 0;
		mem_free(before);
		mem_free(text);
		if (g_live != 0)
			clean = 0;
		budget++;
	}	while (status != 0 && budget < 1000);
	ctl_begin();
	ctl_bool("no_leak", clean);
	ctl_bool("failures_atomic", atomic);
	ctl_bool("failures_seen", budget > 1);
	ctl_str("document", document);
	ctl_end();
	free(document);
	return (0);
}

/**
 * @brief Set "s" to argv[0] on an empty object, stringify it compactly and
 * parse the text back.
 * @details Prints the json_set_string status, the compact text, whether the
 * text parses again and the value read back at "s".
 */
static int	scenario_string_roundtrip(
	int		argc,
	char	**argv
)
{
	JSON	*doc;
	JSON	*back;
	char	*text;

	if (argc != 1)
		return (2);
	doc = json_new();
	if (!doc)
		return (2);
	ctl_begin();
	ctl_status("set", json_set_string(doc, "s", "%s", argv[0]));
	text = json_stringify(doc, 0);
	ctl_str("text", text);
	back = text ? json_parse(text, strlen(text)) : NULL;
	ctl_bool("reparsed", back != NULL);
	ctl_str("value", back ? json_get(back, "s") : NULL);
	ctl_end();
	if (back)
		json_unload(back);
	mem_free(text);
	json_unload(doc);
	return (0);
}

/**
 * @brief json_parse argv[0] and read the leaf at path argv[1].
 * @details Prints whether the text loaded and the leaf text (null when
 * absent), then the compact stringified document.
 */
static int	scenario_parse_get(
	int		argc,
	char	**argv
)
{
	JSON	*doc;
	char	*text;

	if (argc != 2)
		return (2);
	doc = json_parse(argv[0], strlen(argv[0]));
	text = doc ? json_stringify(doc, 0) : NULL;
	ctl_begin();
	ctl_bool("loaded", doc != NULL);
	ctl_str("value", doc ? json_get(doc, "%s", argv[1]) : NULL);
	ctl_str("text", text);
	ctl_end();
	mem_free(text);
	if (doc)
		json_unload(doc);
	return (0);
}

static int	hex_value(
	char	c
)
{
	if (c >= '0' && c <= '9')
		return (c - '0');
	if (c >= 'a' && c <= 'f')
		return (c - 'a' + 10);
	return (-1);
}

/**
 * @brief json_parse the bytes given in lowercase hex by argv[0].
 * @details Prints whether they loaded and the bytes of the string "s" in
 * lowercase hex (raw bytes could be invalid UTF-8 on stdout).
 */
static int	scenario_parse_hex(
	int		argc,
	char	**argv
)
{
	JSON		*doc;
	char		*bytes;
	const char	*value;
	size_t		len;
	size_t		i;

	if (argc != 1 || strlen(argv[0]) % 2)
		return (2);
	len = strlen(argv[0]) / 2;
	bytes = malloc(2 * len + 1);
	if (!bytes)
		return (2);
	for (i = 0; i < len; i++)
	{
		if (hex_value(argv[0][2 * i]) < 0 || hex_value(argv[0][2 * i + 1]) < 0)
			return (free(bytes), 2);
		bytes[i] = (char)(hex_value(argv[0][2 * i]) * 16
				+ hex_value(argv[0][2 * i + 1]));
	}
	doc = json_parse(bytes, len);
	value = doc ? json_get(doc, "s") : NULL;
	ctl_begin();
	ctl_bool("loaded", doc != NULL);
	if (value && strlen(value) <= len)
	{
		for (i = 0; value[i]; i++)
			sprintf(bytes + 2 * i, "%02x", (unsigned char)value[i]);
		ctl_mem("value", bytes, 2 * i);
	}
	else
		ctl_null("value");
	ctl_end();
	if (doc)
		json_unload(doc);
	free(bytes);
	return (0);
}

/**
 * @brief json_parse the first argv[1] bytes of argv[0], copied into an
 * exact-size buffer without a terminating NUL.
 * @details Prints whether they loaded and the compact text.
 */
static int	scenario_parse_length(
	int		argc,
	char	**argv
)
{
	JSON	*doc;
	char	*bytes;
	char	*text;
	size_t	len;

	if (argc != 2)
		return (2);
	len = strtoul(argv[1], NULL, 10);
	if (len > strlen(argv[0]))
		return (2);
	bytes = malloc(len ? len : 1);
	if (!bytes)
		return (2);
	memcpy(bytes, argv[0], len);
	doc = json_parse(bytes, len);
	free(bytes);
	text = doc ? json_stringify(doc, 0) : NULL;
	ctl_begin();
	ctl_bool("loaded", doc != NULL);
	ctl_str("text", text);
	ctl_end();
	mem_free(text);
	if (doc)
		json_unload(doc);
	return (0);
}

/**
 * @brief json_set_unsigned_nb(argv[1]) at path argv[0] on the document
 * argv[2] ({} by default).
 * @details Prints the status, the compact text and json_get of the same
 * path.
 */
static int	scenario_set_path(
	int		argc,
	char	**argv
)
{
	JSON	*doc;
	char	*text;

	if (argc != 2 && argc != 3)
		return (2);
	doc = argc == 3 ? json_parse(argv[2], strlen(argv[2])) : json_new();
	if (!doc)
		return (2);
	ctl_begin();
	ctl_status("status", json_set_unsigned_nb(doc, "%s",
			strtoull(argv[1], NULL, 10), argv[0]));
	text = json_stringify(doc, 0);
	ctl_str("text", text);
	ctl_str("value", json_get(doc, "%s", argv[0]));
	ctl_end();
	mem_free(text);
	json_unload(doc);
	return (0);
}

/**
 * @brief json_get_unsigned or json_get_signed (argv[0]) on the document
 * argv[1] at path argv[2].
 * @details Prints the status and the value, which stays at the sentinel 7
 * when the call fails.
 */
static int	scenario_get_number(
	int		argc,
	char	**argv
)
{
	JSON				*doc;
	unsigned long long	u;
	long long			n;

	if (argc != 3)
		return (2);
	doc = json_parse(argv[1], strlen(argv[1]));
	if (!doc)
		return (2);
	u = 7;
	n = 7;
	ctl_begin();
	if (strcmp(argv[0], "unsigned") == 0)
	{
		ctl_status("status", json_get_unsigned(doc, &u, "%s", argv[2]));
		ctl_uint("value", u);
	}
	else
	{
		ctl_status("status", json_get_signed(doc, &n, "%s", argv[2]));
		ctl_int("value", n);
	}
	ctl_end();
	json_unload(doc);
	return (0);
}

/**
 * @brief Run one json operation with a long field or value, then count the
 * blocks left once every result is released.
 * @details argv[0]: set_string | set_string_field | set_unsigned_field |
 * set_from_array_field | stringify_pretty; argv[1]: length of the generated
 * text (field or value) or the indent width for stringify_pretty. Prints the
 * status and the blocks still allocated (the exit-time mem_free_all would
 * hide them from Valgrind).
 */
static int	scenario_leak_check(
	int		argc,
	char	**argv
)
{
	JSON	*doc;
	char	*text;
	char	*out;
	size_t	len;
	int		status;
	int		values[2] = {1, 2};

	if (argc != 2)
		return (2);
	len = strtoul(argv[1], NULL, 10);
	text = malloc(len + 1);
	if (!text)
		return (2);
	memset(text, 'x', len);
	text[len] = '\0';
	G_SETTINGS.allocator.alloc = counted_alloc;
	G_SETTINGS.allocator.free = counted_free;
	mem_free(mem_alloc(1));
	g_live = 0;
	doc = json_load_str("{\"a\": 1}");
	if (!doc)
		return (free(text), 2);
	status = 0;
	if (strcmp(argv[0], "set_string") == 0)
		status = json_set_string(doc, "s", "%s", text);
	else if (strcmp(argv[0], "set_string_field") == 0)
		status = json_set_string(doc, "%s", "v", text);
	else if (strcmp(argv[0], "set_unsigned_field") == 0)
		status = json_set_unsigned_nb(doc, "%s", 1, text);
	else if (strcmp(argv[0], "set_from_array_field") == 0)
		status = json_set_from_array(doc, "%s", values, 2, json_tok_nbr, text);
	else if (strcmp(argv[0], "stringify_pretty") == 0)
	{
		out = json_stringify(doc, (int)len);
		status = out == NULL;
		mem_free(out);
	}
	else
		return (free(text), 2);
	json_unload(doc);
	free(text);
	ctl_begin();
	ctl_status("status", status);
	ctl_int("leaked_blocks", g_live);
	ctl_end();
	return (0);
}

/**
 * @brief json_foreach over the node at argv[1] ("" for the root): prints
 * key=value pairs ("-" for NULL) and the accessors on NULL.
 */
static int	scenario_foreach(
	int		argc,
	char	**argv
)
{
	JSON	*doc;
	JSON	*node;
	char	seen[256] = "";
	int		count = 0;

	if (argc != 2)
		return (2);
	doc = json_parse(argv[0], strlen(argv[0]));
	node = argv[1][0] ? json_get(doc, "%s", argv[1]) : doc;
	json_foreach(item, node)
	{
		const char	*key = json_get_key(item);
		const char	*value = json_get_value(item);

		count++;
		strncat(seen, key ? key : "-", sizeof(seen) - strlen(seen) - 1);
		strncat(seen, "=", sizeof(seen) - strlen(seen) - 1);
		strncat(seen, value ? value : "-", sizeof(seen) - strlen(seen) - 1);
		strncat(seen, ";", sizeof(seen) - strlen(seen) - 1);
	}
	ctl_begin();
	ctl_bool("loaded", doc != NULL);
	ctl_int("count", count);
	ctl_str("seen", seen);
	ctl_bool("null_safe", !json_first(NULL) && !json_next(NULL)
		&& !json_get_key(NULL) && !json_get_value(NULL));
	count = 0;
	json_foreach(item, NULL)
		count++;
	ctl_int("null_count", count);
	ctl_end();
	if (doc)
		json_unload(doc);
	return (0);
}

/** @brief json_parse argv[0] and print json_stringify(doc, argv[1]). */
static int	scenario_stringify(
	int		argc,
	char	**argv
)
{
	JSON	*doc;
	char	*text;

	if (argc != 2)
		return (2);
	doc = json_parse(argv[0], strlen(argv[0]));
	if (!doc)
		return (2);
	text = json_stringify(doc, atoi(argv[1]));
	ctl_begin();
	ctl_str("text", text);
	ctl_end();
	mem_free(text);
	json_unload(doc);
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"set", scenario_set},
	{"set_alloc_failures", scenario_set_alloc_failures},
	{"string_roundtrip", scenario_string_roundtrip},
	{"parse_get", scenario_parse_get},
	{"parse_hex", scenario_parse_hex},
	{"parse_length", scenario_parse_length},
	{"set_path", scenario_set_path},
	{"get_number", scenario_get_number},
	{"leak_check", scenario_leak_check},
	{"foreach", scenario_foreach},
	{"stringify", scenario_stringify},
	{NULL, NULL}
};

/* ----| Public     |----- */

int	main(
	int		argc,
	char	**argv
)
{
	return (ctl_main(g_scenarios, argc, argv));
}
