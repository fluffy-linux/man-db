/*
 * pathsearch.c: $PATH-searching functions.
 *
 * Copyright (C) 2004, 2007, 2008, 2009, 2011 Colin Watson.
 *
 * This file is part of man-db.
 *
 * man-db is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * man-db is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with man-db; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA.
 */

#ifdef HAVE_CONFIG_H
#  include "config.h"
#endif /* HAVE_CONFIG_H */

#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include <glob.h>

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "gettext.h"
#define _(String) gettext (String)

#include "xalloc.h"
#include "xgetcwd.h"
#include "xvasprintf.h"

#include "manconfig.h"

#include "fatal.h"
#include "pathsearch.h"

static bool pathsearch (const char *name, const mode_t bits)
{
	char *path = getenv ("PATH");
	struct stat st;
	glob_t gl;
	bool ret = false;

	if (!path)
		/* Eh? Oh well. */
		return false;

	if (strchr (name, '/')) {
		/* Qualified name; look directly. */
		if (stat (name, &st) == -1)
			return false;
		if (S_ISREG (st.st_mode) && (st.st_mode & bits))
			return true;
		return false;
	}

	memset (&gl, 0, sizeof (gl));
	if (glob (path, GLOB_PATHS | GLOB_NOESCAPE, NULL, &gl) == 0) {
		for (size_t i = 0; i < gl.gl_pathc; ++i) {
			char *filename = xasprintf ("%s/%s", gl.gl_pathv[i], name);
			assert (filename);
			if (stat (filename, &st) == 0 &&
			    S_ISREG (st.st_mode) && (st.st_mode & bits)) {
				free (filename);
				ret = true;
				break;
			}
			free (filename);
		}
	}
	globfree (&gl);

	return ret;
}

bool pathsearch_executable (const char *name)
{
	return pathsearch (name, 0111);
}

bool directory_on_path (const char *dir)
{
	char *cwd = NULL;
	char *path = getenv ("PATH");
	glob_t gl;
	bool ret = false;

	if (!path)
		/* Eh? Oh well. */
		return false;

	memset (&gl, 0, sizeof (gl));
	if (glob (path, GLOB_PATHS | GLOB_NOESCAPE | GLOB_NOCHECK, NULL, &gl) == 0) {
		for (size_t i = 0; i < gl.gl_pathc; ++i) {
			const char *element = gl.gl_pathv[i];
			if (STREQ (element, dir)) {
				ret = true;
				break;
			}
			if (STREQ (element, ".")) {
				if (!cwd)
					cwd = xgetcwd ();
				if (!cwd)
					fatal (errno, _ ("can't determine current "
					                 "directory"));
				if (STREQ (cwd, dir)) {
					ret = true;
					break;
				}
			}
		}
	}
	globfree (&gl);

	free (cwd);
	return ret;
}
