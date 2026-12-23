/**
 * @file map.h
 * @brief Public API of the hash map: string keys, borrowed values.
 *
 * Keys are copied into the map; values are borrowed pointers the map never
 * frees. The map grows on hash_map_add once its load factor would exceed
 * 3/4. Integer results are 0 on success or a positive errno value.
 */
#ifndef GENESIS_TYPES_MAP_H
# define GENESIS_TYPES_MAP_H
# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
# include <stdbool.h>
# include <stddef.h>
# include <sys/types.h>

/* ************************************************************************** */
/*                                 Types                                      */
/* ************************************************************************** */

typedef struct s_hash_map_entry	t_hash_map_entry;
typedef struct s_hash_map		t_hash_map;

struct s_hash_map_entry
{
	char				*key;	// copy owned by the entry
	void				*value;	// borrowed
	size_t				hash;
	t_hash_map_entry	*next;
};

/** @brief Caller-owned map; initialize to {0} before hash_map_setup. */
struct s_hash_map
{
	t_hash_map_entry	**map;		// bucket array
	size_t				capacity;	// number of buckets
	size_t				length;		// number of entries
};

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

/** @brief FNV-1a hash of a NUL-terminated string. */
size_t	hash_fnv1a(
	const char *str
);

/**
 * @brief Initialize a zero-initialized map with a nonzero bucket count.
 * @param map Caller-owned map initialized to {0}; an active map is rejected.
 * @param size Number of buckets.
 * @return 0, EINVAL (NULL map, size 0, active map), EOVERFLOW or ENOMEM.
 * On failure the map remains empty.
 * @code{.c}
 * t_hash_map map = {0};
 * hash_map_setup(&map, 17);
 * @endcode
 */
int		hash_map_setup(
	t_hash_map *const	map,
	const size_t		size
);

/**
 * @brief Free the copied keys, entries and bucket array, then reset the map
 * to {0}. Values are borrowed and never freed.
 * @return 0, or EINVAL for NULL.
 */
int		hash_map_destroy(
	t_hash_map *const	map
);

/**
 * @brief Copy a key and store a borrowed value pointer (may be NULL).
 * @details Grows the bucket array (2 * capacity + 1) first when the new
 * length would exceed 3/4 of the capacity; a failed growth is ignored, the
 * entry is still added.
 * @return 0, EEXIST when the key is present (its value is unchanged; use
 * hash_map_replace), EINVAL (NULL map or key, map not set up) or ENOMEM.
 */
int		hash_map_add(
	t_hash_map *const	map,
	const char *const	key,
	void *const			value
);

/**
 * @brief Find a borrowed value by key.
 * @return The stored pointer, or NULL if absent or invalid. A stored NULL is
 * indistinguishable from an absent key: use hash_map_contains.
 */
void	*hash_map_find(
	const t_hash_map *const	map,
	const char *const		key
);

/**
 * @brief Address of the value slot of an existing key.
 * @return The slot, or NULL if absent or invalid. Valid until the entry is
 * removed, the map is resized (hash_map_add may resize) or destroyed.
 */
void	**hash_map_find_ptr(
	t_hash_map *const	map,
	const char *const	key
);

/** @brief Remove a key and free its entry; an absent key has no effect. */
void	hash_map_remove(
	t_hash_map *const	map,
	const char *const	key
);

/** @brief Whether the key exists, including with a NULL value. */
bool	hash_map_contains(
	const t_hash_map *const	map,
	const char *const		key
);

/**
 * @brief Replace the borrowed value of an existing key.
 * @return 0, ENOENT for an absent key, or EINVAL.
 */
int		hash_map_replace(
	t_hash_map *const	map,
	const char *const	key,
	void *const			value
);

/**
 * @brief Rehash every entry into a new bucket array.
 * @param size Positive bucket count; -1 grows to 2 * capacity + 1.
 * @return 0, EINVAL, EOVERFLOW or ENOMEM. Failure leaves the map unchanged.
 */
int		hash_map_resize(
	t_hash_map *const	map,
	const ssize_t		size
);

#endif	// GENESIS_TYPES_MAP_H
