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
#include <stdint.h>

#if !defined(COOKIE_TO_LINKMAP_H_)
#define COOKIE_TO_LINKMAP_H_

/**
 * For an opaque key, cookie, add an association with a specific link map.
 * Returns -1 on error and 0 on success.
 **/
int add_to_cookie_map(uintptr_t *cookie, struct link_map *map);

/**
 * Removes the cookie and its associated map
 * Returns -1 on error and 0 on success;
 **/
int rm_from_cookie_map(uintptr_t *cookie);

/**
 * For a given cookie, return the associated link_map
 * Returns NULL on error.
 **/
struct link_map *get_linkmap_from_cookie(uintptr_t *cookie);

#endif
