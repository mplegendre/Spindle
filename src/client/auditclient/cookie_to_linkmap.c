/*
This file is part of Spindle.  For copyright information see the COPYRIGHT 
file in the top level directory, or at 
https://github.com/hpc/Spindle/blob/master/COPYRIGHT

This program is free software; you can redistribute it and/or modify it under
the terms of the GNU Lesser General Public License (as published by the Free Software
Foundation) version 2.1 dated February 1999.  This program is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the IMPLIED
WARRANTY OF MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the terms 
and conditions of the GNU Lesser General Public License for more details.  You should 
have received a copy of the GNU Lesser General Public License along with this 
program; if not, write to the Free Software Foundation, Inc., 59 Temple
Place, Suite 330, Boston, MA 02111-1307 USA
*/

#define _GNU_SOURCE
#include <link.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/types.h>

/**
 * Open-addressing hash table (linear probing) keyed on the cookie pointer
 * value.  The table size is always a power of two.  Deletion uses backward
 * shifting, so there are no tombstones.  The table grows (doubles) when it
 * exceeds a 1/2 load factor and is never shrunk.
 **/

#define COOKIE_MAP_INITIAL_SIZE 64

struct cookie_map_entry {
   uintptr_t *cookie;          /* NULL marks an empty slot */
   struct link_map *map;
};

static struct cookie_map_entry *cookie_table = NULL;
static size_t cookie_table_size = 0;   /* number of slots, power of 2 */
static size_t cookie_table_count = 0;  /* number of occupied slots */

static size_t hash_cookie(uintptr_t *cookie)
{
   /* 64-bit mix (from MurmurHash3's finalizer) to spread pointer bits */
   uint64_t h = (uint64_t) (uintptr_t) cookie;
   h ^= h >> 33;
   h *= 0xff51afd7ed558ccdULL;
   h ^= h >> 33;
   h *= 0xc4ceb9fe1a85ec53ULL;
   h ^= h >> 33;
   return (size_t) h;
}

/* Returns the slot holding cookie, or the empty slot where it would go */
static size_t find_slot(struct cookie_map_entry *table, size_t size, uintptr_t *cookie)
{
   size_t mask = size - 1;
   size_t i = hash_cookie(cookie) & mask;
   while (table[i].cookie && table[i].cookie != cookie)
      i = (i + 1) & mask;
   return i;
}

static int resize_cookie_table(size_t new_size)
{
   struct cookie_map_entry *new_table;
   size_t i;

   new_table = (struct cookie_map_entry *) malloc(new_size * sizeof(*new_table));
   if (!new_table)
      return -1;
   memset(new_table, 0, new_size * sizeof(*new_table));

   for (i = 0; i < cookie_table_size; i++) {
      if (cookie_table[i].cookie) {
         size_t slot = find_slot(new_table, new_size, cookie_table[i].cookie);
         new_table[slot] = cookie_table[i];
      }
   }

   free(cookie_table);
   cookie_table = new_table;
   cookie_table_size = new_size;
   return 0;
}

/**
 * For an opaque key, cookie, add an association with a specific link map.
 * Returns -1 on error and 0 on success.
 **/
int add_to_cookie_map(uintptr_t *cookie, struct link_map *map)
{
   size_t slot;

   if (!cookie)
      return -1;

   if (!cookie_table || (cookie_table_count + 1) * 2 > cookie_table_size) {
      size_t new_size = cookie_table_size ? cookie_table_size * 2 : COOKIE_MAP_INITIAL_SIZE;
      if (resize_cookie_table(new_size) == -1)
         return -1;
   }

   slot = find_slot(cookie_table, cookie_table_size, cookie);
   if (!cookie_table[slot].cookie) {
      cookie_table[slot].cookie = cookie;
      cookie_table_count++;
   }
   /* If the cookie already exists, its map is replaced */
   cookie_table[slot].map = map;
   return 0;
}

/**
 * Removes the cookie and its associated map
 * Returns -1 on error and 0 on success;
 **/
int rm_from_cookie_map(uintptr_t *cookie)
{
   size_t mask, i, j, home;

   if (!cookie || !cookie_table)
      return -1;

   mask = cookie_table_size - 1;
   i = find_slot(cookie_table, cookie_table_size, cookie);
   if (!cookie_table[i].cookie)
      return -1;

   /* Backward-shift deletion: pull later entries in the probe run into the
      hole if their home slot doesn't lie cyclically in (i, j]. */
   j = i;
   for (;;) {
      j = (j + 1) & mask;
      if (!cookie_table[j].cookie)
         break;
      home = hash_cookie(cookie_table[j].cookie) & mask;
      if (((j - home) & mask) >= ((j - i) & mask)) {
         cookie_table[i] = cookie_table[j];
         i = j;
      }
   }
   cookie_table[i].cookie = NULL;
   cookie_table[i].map = NULL;
   cookie_table_count--;
   return 0;
}

/**
 * For a given cookie, return the associated link_map
 * Returns NULL on error.
 **/
struct link_map *get_linkmap_from_cookie(uintptr_t *cookie)
{
   size_t slot;

   if (!cookie || !cookie_table)
      return NULL;

   slot = find_slot(cookie_table, cookie_table_size, cookie);
   return cookie_table[slot].cookie ? cookie_table[slot].map : NULL;
}
