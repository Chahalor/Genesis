/**
 * @file map.c
 * @brief Hash map with copied string keys and borrowed values (types/map.h).
 * @details Entries and buckets come from G_SETTINGS.allocator, not the memory
 * manager: the caller owns the map and releases it with hash_map_destroy.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdint.h>
#include <string.h>

	/* Internal */
#include "genesis/types/map.h"

	/* External */
#include "genesis/core/setting/setting.h"

/* ----| Internals  |----- */

static t_hash_map_entry	**map_slot__(
	const t_hash_map *const	map,
	const char *const		key,
	const size_t			hash
)
{
	t_hash_map_entry	**slot;

	slot = &map->map[hash % map->capacity];
	while (*slot && ((*slot)->hash != hash || strcmp((*slot)->key, key)))
		slot = &(*slot)->next;
	return (slot);
}

/** @return	the slot holding key (*slot is NULL when absent), NULL if invalid */
static t_hash_map_entry	**map_find__(
	const t_hash_map *const	map,
	const char *const		key
)
{
	if (!map || !key || !map->map)
		return (NULL);
	return (map_slot__(map, key, hash_fnv1a(key)));
}

/* ----| Public     |----- */

size_t	hash_fnv1a(
	const char *str
)
{
	uint64_t	hash = 14695981039346656037ULL;

	while (*str)
	{
		hash ^= (unsigned char)*str++;
		hash *= 1099511628211ULL;
	}
	return ((size_t)hash);
}

int	hash_map_setup(
	t_hash_map *const	map,
	const size_t		size
)
{
	if (!map || !size || map->map)
		return (EINVAL);
	if (size > SIZE_MAX / sizeof(*map->map))
		return (EOVERFLOW);
	map->map = G_SETTINGS.allocator.alloc(sizeof(*map->map) * size);
	if (!map->map)
		return (ENOMEM);
	memset(map->map, 0, sizeof(*map->map) * size);
	map->capacity = size;
	map->length = 0;
	return (0);
}

int	hash_map_destroy(
	t_hash_map *const	map
)
{
	t_hash_map_entry	*entry;
	t_hash_map_entry	*next;

	if (!map)
		return (EINVAL);
	for (size_t i = 0; map->map && i < map->capacity; i++)
	{
		for (entry = map->map[i]; entry; entry = next)
		{
			next = entry->next;
			G_SETTINGS.allocator.free(entry);
		}
	}
	G_SETTINGS.allocator.free(map->map);
	*map = (t_hash_map){0};
	return (0);
}

int	hash_map_add(
	t_hash_map *const	map,
	const char *const	key,
	void *const			value
)
{
	t_hash_map_entry	**slot;
	t_hash_map_entry	*entry;
	size_t				length;

	slot = map_find__(map, key);
	if (!slot)
		return (EINVAL);
	if (*slot)
		return (EEXIST);
	length = strlen(key);
	if (length > SIZE_MAX - sizeof(*entry) - 1)
		return (EOVERFLOW);
	// load factor 3/4; a failed growth keeps the current buckets
	if (map->length >= SIZE_MAX / 4 || (map->length + 1) * 4 > map->capacity * 3)
		(void)hash_map_resize(map, -1);
	entry = G_SETTINGS.allocator.alloc(sizeof(*entry) + length + 1);
	if (!entry)
		return (ENOMEM);
	entry->key = (char *)(entry + 1);
	memcpy(entry->key, key, length + 1);
	entry->value = value;
	entry->hash = hash_fnv1a(key);
	entry->next = NULL;
	*map_slot__(map, key, entry->hash) = entry;
	map->length++;
	return (0);
}

void	*hash_map_find(
	const t_hash_map *const	map,
	const char *const		key
)
{
	t_hash_map_entry *const *const	slot = map_find__(map, key);

	return (slot && *slot ? (*slot)->value : NULL);
}

void	**hash_map_find_ptr(
	// cppcheck-suppress constParameterPointer ; the returned slot lets the caller write the value
	t_hash_map *const	map,
	const char *const	key
)
{
	t_hash_map_entry *const *const	slot = map_find__(map, key);

	return (slot && *slot ? &(*slot)->value : NULL);
}

void	hash_map_remove(
	t_hash_map *const	map,
	const char *const	key
)
{
	t_hash_map_entry **const	slot = map_find__(map, key);
	t_hash_map_entry			*entry;

	if (!slot || !*slot)
		return ;
	entry = *slot;
	*slot = entry->next;
	G_SETTINGS.allocator.free(entry);
	map->length--;
}

bool	hash_map_contains(
	const t_hash_map *const	map,
	const char *const		key
)
{
	t_hash_map_entry *const *const	slot = map_find__(map, key);

	return (slot && *slot);
}

int	hash_map_replace(
	// cppcheck-suppress constParameterPointer ; writes an entry of the map
	t_hash_map *const	map,
	const char *const	key,
	void *const			value
)
{
	t_hash_map_entry *const *const	slot = map_find__(map, key);

	if (!slot)
		return (EINVAL);
	if (!*slot)
		return (ENOENT);
	(*slot)->value = value;
	return (0);
}

int	hash_map_resize(
	t_hash_map *const	map,
	const ssize_t		size
)
{
	t_hash_map_entry	**buckets;
	t_hash_map_entry	*entry;
	t_hash_map_entry	*next;
	size_t				capacity;

	if (!map || !map->map || !size || size < -1)
		return (EINVAL);
	if (size == -1 && map->capacity > (SIZE_MAX - 1) / 2)
		return (EOVERFLOW);
	capacity = size == -1 ? map->capacity * 2 + 1 : (size_t)size;
	if (capacity > SIZE_MAX / sizeof(*buckets))
		return (EOVERFLOW);
	if (capacity == map->capacity)
		return (0);
	buckets = G_SETTINGS.allocator.alloc(sizeof(*buckets) * capacity);
	if (!buckets)
		return (ENOMEM);
	memset(buckets, 0, sizeof(*buckets) * capacity);
	for (size_t i = 0; i < map->capacity; i++)
	{
		for (entry = map->map[i]; entry; entry = next)
		{
			next = entry->next;
			entry->next = buckets[entry->hash % capacity];
			buckets[entry->hash % capacity] = entry;
		}
	}
	G_SETTINGS.allocator.free(map->map);
	map->map = buckets;
	map->capacity = capacity;
	return (0);
}
