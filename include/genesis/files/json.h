/**
 * @file json.h
 * @brief API public for the json module
 *
 * This module manage all interaction with json file/struct.
 * From reading thems, modifing thems and writing thems.
 *
 * @ingroup json
 */
#ifndef GENESIS_FILES_JSON_H
# define GENESIS_FILES_JSON_H
# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>

/* -----| Globals   |----- */
# include "genesis/standards/lib_config.h"
# include "genesis/standards/lib_standards.h"

/* -----| Internals |----- */
# include "json/types.h"

/* -----| Modules   |----- */
#include "genesis/memory.h"
#include "genesis/processor/processor.h"

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

/**
 * @def	json_foreach
 *
 * @brief	Loop over the direct children of a JSON object or array node.
 *
 * Creates a loop variable `JSON *var` and walks the children with
 * json_first() and json_next(). A NULL or empty node gives an empty loop.
 *
 * @param	var		Name of the loop-local `JSON *` variable to create.
 * @param	node	Object or array node whose direct children are visited.
 *
 * @version	2.0.0
 */
# define json_foreach(var, node)						\
	for (JSON *(var) = json_first(node);				\
		(var) != NULL;									\
		(var) = json_next(var))

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

/* *************** */
/*     loading     */
/* *************** */

/**
 * @brief	load a json from a file
 * 
 * @param	filename	the file to load the json from
 * 
 * @return	the loaded json or NULL in case of error
 * 
 * @example	JSON	*var = json_load("file.json");
 * 
 * @version	1.0.0
*/
JSON	*json_load(
			const char *const restrict _filename
			);

/**
 * @brief	load the json variable from the given format
 * 
 * use the same format than printf
 * 
 * @param	format	the format to be loaded
 * 
 * @return	the JSON variable or NULL in case of error
 * 
 * @example	JSON	*var = json_load_str("{\"bob\": 10}");
 * @example	JSON	*var = json_load_str("{\"bob\": %d}", 10);
 * 
 * @version	2.0.0
 */
JSON	*json_load_str(
			const char *const restrict _format,
			...
			);

/**
 * @brief	parse a JSON text, without any printf format interpretation
 * 
 * reads at most `length` bytes of `text`; `text` need not be NUL-terminated.
 * strings are decoded (RFC 8259 escapes, \\uXXXX to UTF-8); a string with
 * invalid UTF-8, a raw control character or \\u0000 is rejected.
 * 
 * @param	text	the JSON text
 * @param	length	the number of bytes of `text` to parse
 * 
 * @return	the parsed json or NULL in case of error (invalid text, NULL text)
 * 
 * @example	JSON	*var = json_parse(text, strlen(text));
 * 
 * @version	1.0.0
 */
JSON	*json_parse(
			const char *const text,
			const size_t length
			);

/**
 * @brief	alocate an empty JSON object
 * 
 * @return	the empty json object or NULL if the alloc failed
 * 
 * @example	JSON	*var = json_new();
 * 
 * @version	1.0.0
 */
JSON	*json_new(void);

/**
 * @brief	unload and free a JSON struct
 * 
 * @param	json	the json to be freed
 * 
 * @return	error_none or the errnum of the error
 * 
 * @version	1.0.0
 */
int		json_unload(
			JSON *_json
			);

/* *************** */
/*     Reading     */
/* *************** */

/**
 * @brief	get the json node of the current path starting with the passed node
 * 
 * @param	json	the current json node
 * @param	format	the field to be accessed
 * 
 * @return	the wanted node or NULL if not found
 * 
 * @example char	*var = json_get(json, "data.key.git")
 * @example char	*var = json_get(json, "data/key/git")
 * @example char	*var = json_get(json, "data/%s/git", "key")
 * @example char	*var = json_get(json, "build\\.release")	// the key "build.release"
 * 
 * @note	in every path (json_get, json_set_*, json_unset, json_remove),
 * 			`.` and `/` separate the levels; `\\.`, `\\/` and `\\\\` stand for
 * 			a literal `.`, `/` and `\\` inside a key.
 * 
 * @version 2.1.0
 */
void	*json_get(
			JSON *_json,
			const char *const restrict _field,
			...
			);

/**
 * @brief	read an integer number as unsigned long long / long long
 * 
 * @param	json	the current json node
 * @param	out		receives the value on success, untouched otherwise
 * @param	field	the field path (printf format, see json_get)
 * 
 * @return	error_none or the errno of the failure
 * @retval		`EINVAL`: NULL json, out or field
 * @retval		`ENOENT`: no node at field
 * @retval		`EDOM`: the node is not an integer number (string "5", bool, 1.5, 1e3, or a negative value for json_get_unsigned)
 * @retval		`ERANGE`: the value does not fit in the output type
 * 
 * @example	unsigned long long	n; json_get_unsigned(json, &n, "build.%s", "number");
 * 
 * @version	1.0.0
 */
int		json_get_unsigned(
			JSON *const json,
			unsigned long long *const out,
			const char *const field,
			...
			);

int		json_get_signed(
			JSON *const json,
			long long *const out,
			const char *const field,
			...
			);

/**
 * @brief	return the size of all element of the json, it is the total number of byte allocated by the json
 * 
 * @param	json	The targeted json variable
 * 
 * @return	the total size (bytes) of the object
 * 
 * @version	1.0.0
*/
size_t	json_sizeof(
			const JSON *const restrict _json
			);

/**
 * @brief	return the number of element of the json
 * 
 * @param	json	the targeted json
 * 
 * @return	the numer of element of the json
 * 
 * @version	1.0.0
 */
size_t	json_len(
			const JSON *const restrict _json
			);

/* *************** */
/*     Writing     */
/* *************** */


// int		json_set(
// 			JSON *_json,
// 			const char *const restrict _field,
// 			const void *_value,
// 			const unsigned int _type,
// 			...
// 			);

/**
 * @brief	set the field of the json element with _value
 * 
 * @param	json	the json element
 * @param	field	the field to be set
 * @param	value	the value to be writen
 * 
 * @return	the errnum of the action
 * 
 * @example json_set(json, "data.key.git.user1", var, json_str);
 * @example json_set(json, "data.key.git.%s", var, json_str, "user1");
 * @example json_set(json, "data.key.git.user1", "bob is %s", json_str, "bob");
 * 
 * @version	3.0.0
*/
#define json_set(json, field, var, ...) \
	__builtin_choose_expr( \
		_is_number(var), \
		__builtin_choose_expr( \
			_is_signed(var), \
			json_set_signed_nb, \
			json_set_unsigned_nb \
		), \
		__builtin_choose_expr( \
			_is_string(var), \
			json_set_string, \
			json_set_wild \
		) \
	)(json, field, var, ##__VA_ARGS__)

int	json_set_signed_nb(
	JSON *const json,
	const char *const field,
	signed long long var, ...
);

int	json_set_unsigned_nb(
	JSON *const json,
	const char *const field,
	unsigned long long var, ...
);

int	json_set_string(
	JSON *const json,
	const char *const field,
	char *var, ...
);

int	json_set_obj(
	JSON *const json,
	const char *const field,
	JSON *var, ...
);

int	json_set_array(
	JSON *const json,
	const char *const field,
	void *var, ...
);

int	json_set_wild(
	JSON *const json,
	const char *const field,
	const void *var,
	int type, ...
);

/**
 * @brief	set the array field of the json element from a C array
 * 
 * @param	json	the json element
 * @param	field	the field to be set
 * @param	array	the source array
 * @param	len		the number of elements in array
 * @param	type	the json element type for each entry
 * 
 * @return	the errnum of the action
 * 
 * @example json_set_from_array(json, "data.list", (int[]){1,2,3}, 3, json_tok_nbr);
 * @example json_set_from_array(json, "data.names", (char *[]){"bob","alice"}, 2, json_tok_str);
 * 
 * @version	2.1.0
*/
int		json_set_from_array(
			JSON *_json,
			const char *const restrict _field,
			void *const _array,
			const size_t _length,
			const int _type,
			...
			);

/**
 * @brief	add a new value at the end of the array.
 * `json` should be the node of the array.
 * 
 * @param	json	the current array node to the data will be append
 * @param	value	the value du be append to the array
 * @param	type	the type of `value`
 * 
 * @return	errnum of the action
 * 
 * @example:
 * JSON	*array = json_get(main_json, "data.array");	// we get the node of the array
 * json_array_append(array, "hello", json_tok_str);
 * json_array_append(array, other_json, json_tok_obj);
 * 
 * @version	2.0.0
 */
int		json_array_append(
			JSON *const _json,
			void *const _value,
			const int _type
			);

/**
 * @brief	remove the value at the `index`
*/
int		json_array_pop(
			JSON *const _json,
			const size_t _index
			);

/**
 * @brief	unset the field of the json element based on _field
 * 
 * handle va args for field
 * this function will **not** free what it unset
 * 
 * @param	json	the json element
 * @param	field	the field to be set
 * 
 * @return	the errnum of the action
 * 
 * @example json_set(json, "data.key.git.user1");
 * @example json_set(json, "data.key.%s.user1", "git");
 * 
 * @version	2.0.0
*/
int		json_unset(
			JSON *_json,
			const char *const restrict _field,
			...
			);

/**
 * @brief	remove the field of the json element based on _field
 * 
 * handle va args for field
 * this function will free what it remove
 * 
 * @param	json	the json element
 * @param	field	the field to be set
 * 
 * @return	the errnum of the action
 * 
 * @example json_remove(json, "data.key.git.user1");
 * @example json_remove(json, "data.key.%s.user1", "git");
 * 
 * @version	2.0.0
*/
int		json_remove(
			JSON *_json,
			const char *const restrict _field,
			...
			);


/* *************** */
/*     Saving      */
/* *************** */

/**
 * @brief	dump the content of the `json` to `file`
 * 
 * @param	json	the json struct to be dump
 * @param	file	the FILE where to dump
 * @param	pretty	number of space added to be humanly readable
 * 
 * @return	error_none or the error code of the failure
 * @retval		`error_invalid_arg`: invalid args
 * @retval		`json_error_io`: invalid/unreadable file
 * @retval		`error_alloc_fail`: allocation failure
 * 
 * @example	json_dump(json, stdout, 4);	// will print the json in the stdout with 4 space has indent
 * @example	json_dump(json, stdout, 0);	// will print the json in the stdout with no space has indent
 * @example	json_dump(json, NULL, 0);	// will failed
 * 
 * @note	use `json_stringify` logic to create the string
 * 
 * @version	1.0.1
 */
int		json_dump(
			JSON *const restrict _json,
			FILE *const _file,
			const int _pretty
			);

/**
 * @brief	return a string of `json`
 * 
 * @param	json	the json struct to be stringify
 * @param	pretty	number of space added to be humanly readable
 * 
 * @return	error_none or the error code of the failure
 * @retval		`error_invalid_arg`: invalid args
 * @retval		`error_alloc_fail`: allocation failure
 * 
 * @example	char	*str = json_stringify(json , 4);
 * @example	char	*str = json_stringify(json , 0);
 * 
 * @note	strings and keys are escaped (RFC 8259 § 7): `"`, `\\` and the
 * 			control characters below 0x20.
 * 
 * @version	1.0.1
 */
char	*json_stringify(
			JSON *_json,
			const int pretty
			);

/* *************** */
/*     checks      */
/* *************** */

/**
 * @brief	assert the type of the current node
 * 
 * @param	node	the node to be tested
 * @param	type	the type to be compared
 * 
 * @return	true or false depending of the result
 * 
 * @version	1.0.0
*/
int		json_assert_type(
			const JSON *const _node,
			const int type
			);

/**
 * @brief	return the type of the current node
 * 
 * @param	node	the node examined
 * 
 * @return	the node type
 * 
 * @version	1.0.0
*/
int		json_get_type(
			const JSON *const _node
			);

/**
 * @brief	Return the first child of a node, as json_foreach() does.
 *
 * @param	node	Object or array node. May be NULL.
 *
 * @return	The first child, or NULL when `node` is NULL or has no child.
 */
JSON	*json_first(
			const JSON *const node
			);

/**
 * @brief	Return the next sibling of a node, as json_foreach() does.
 *
 * @param	node	A child returned by json_first() or json_next(). May be NULL.
 *
 * @return	The next sibling, or NULL after the last one or for NULL.
 */
JSON	*json_next(
			const JSON *const node
			);

/**
 * @brief	Return the key of a node, for instance inside json_foreach().
 *
 * @param	node	Node to inspect. May be NULL.
 *
 * @return	The key, owned by the document, or NULL for NULL, the root and
 * 			array elements.
 */
const char	*json_get_key(
			const JSON *const node
			);

/**
 * @brief	Return the value of a scalar node as text, for instance inside
 * 			json_foreach() over an array.
 *
 * @param	node	Node to inspect. May be NULL.
 *
 * @return	The value, owned by the document, or NULL for NULL, objects and
 * 			arrays.
 */
const char	*json_get_value(
			const JSON *const node
			);

#endif //!GENESIS_FILES_JSON_H
