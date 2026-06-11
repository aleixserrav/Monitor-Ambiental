/*

<https://github.com/rafagafe/tiny-json>

  Licensed under the MIT License <http://opensource.org/licenses/MIT>.
  SPDX-License-Identifier: MIT
  Copyright (c) 2016-2018 Rafa Garcia <rafagarcia77@gmail.com>.

  Permission is hereby  granted, free of charge, to any  person obtaining a copy
  of this software and associated  documentation files (the "Software"), to deal
  in the Software  without restriction, including without  limitation the rights
  to  use, copy,  modify, merge,  publish, distribute,  sublicense, and/or  sell
  copies  of  the Software,  and  to  permit persons  to  whom  the Software  is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE  IS PROVIDED "AS  IS", WITHOUT WARRANTY  OF ANY KIND,  EXPRESS  OR
  IMPLIED,  INCLUDING BUT  NOT  LIMITED TO  THE  WARRANTIES OF  MERCHANTABILITY,
  FITNESS FOR  A PARTICULAR PURPOSE AND  NONINFRINGEMENT. IN NO EVENT  SHALL THE
  AUTHORS  OR COPYRIGHT  HOLDERS  BE  LIABLE FOR  ANY  CLAIM,  DAMAGES OR  OTHER
  LIABILITY, WHETHER IN AN ACTION OF  CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE  OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.

*/

#ifndef TINY_JSON_H_
#define TINY_JSON_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#define json_containerOf(ptr, type, member) \
    ((type*)((char*)(ptr) - offsetof(type, member)))

/** Supported JSON property types. */
typedef enum {
    JSON_OBJ,
    JSON_ARRAY,
    JSON_TEXT,
    JSON_BOOLEAN,
    JSON_INTEGER,
    JSON_REAL,
    JSON_NULL
} jsonType_t;

/** JSON property/node descriptor. */
typedef struct json_s {
    struct json_s* sibling; /**< Next property in the same object/array. */
    char const* name;       /**< Property name, or NULL for array items/root. */
    union {
        char const* value;  /**< Null-terminated value for primitive nodes. */
        struct {
            struct json_s* child;      /**< First child for JSON_OBJ/JSON_ARRAY. */
            struct json_s* last_child; /**< Last child, used internally while parsing. */
        } c;
    } u;
    jsonType_t type;        /**< Node type. */
} json_t;

/** Pool interface used by json_createWithPool(). */
typedef struct jsonPool_s jsonPool_t;

struct jsonPool_s {
    json_t* (*init)(jsonPool_t* pool);
    json_t* (*alloc)(jsonPool_t* pool);
};

/**
 * Parse a JSON object or array using a caller-provided static node array.
 *
 * @param str Mutable JSON string. The parser modifies it in-place.
 * @param mem Array of json_t nodes used as the parser storage.
 * @param qty Number of elements in mem.
 * @return Root JSON node on success, NULL on parse/storage error.
 */
json_t const* json_create(char* str, json_t mem[], unsigned int qty);

/**
 * Parse a JSON object or array using a custom pool.
 *
 * @param str Mutable JSON string. The parser modifies it in-place.
 * @param pool Custom allocation pool.
 * @return Root JSON node on success, NULL on parse/storage error.
 */
json_t const* json_createWithPool(char* str, jsonPool_t* pool);

/** Get the name of a JSON property, or NULL for unnamed nodes. */
static inline char const* json_getName(json_t const* json) {
    return json->name;
}

/** Get the raw null-terminated value string of a primitive JSON node. */
static inline char const* json_getValue(json_t const* property) {
    return property->u.value;
}

/** Get the type of a JSON node. */
static inline jsonType_t json_getType(json_t const* json) {
    return json->type;
}

/** Get the next sibling node, or NULL if this is the last sibling. */
static inline json_t const* json_getSibling(json_t const* json) {
    return json->sibling;
}

/** Get the first child of a JSON object or array. */
static inline json_t const* json_getChild(json_t const* json) {
    return json->u.c.child;
}

/** Search a direct property by name inside a JSON object. */
json_t const* json_getProperty(json_t const* obj, char const* property);

/** Search a direct property by name and return its primitive value string. */
char const* json_getPropertyValue(json_t const* obj, char const* property);

/** Get a boolean node as bool. The node type must be JSON_BOOLEAN. */
static inline bool json_getBoolean(json_t const* property) {
    return *property->u.value == 't';
}

/** Get an integer node as int64_t. The node type must be JSON_INTEGER. */
static inline int64_t json_getInteger(json_t const* property) {
    return strtoll(property->u.value, (char**)NULL, 10);
}

/** Get a real node as double. The node type must be JSON_REAL. */
static inline double json_getReal(json_t const* property) {
    return strtod(property->u.value, (char**)NULL);
}

#ifdef __cplusplus
}
#endif

#endif /* TINY_JSON_H_ */
