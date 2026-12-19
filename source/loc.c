/*
This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the GNU General Public License for more details.

*/
// loc.c -- the 2021 release's text (localization/loc_english.txt): lines of
//   key = "text" // a comment
// with \n and \" in the text; keys with a <platform list> are other
// platforms' and skipped

#include <stdlib.h>

#include "quakedef.h"

typedef struct
{
	const char	*key;
	const char	*text;
} locentry_t;

static locentry_t	*loc_entries;
static int			loc_count;

static int LOC_Compare (const void *a, const void *b)
{
	return strcmp (((const locentry_t *)a)->key, ((const locentry_t *)b)->key);
}

// the order to sort in: by key, a key the file has twice in the file's order
// (the first one is the one used, as other engines do)
static int LOC_CompareSort (const void *a, const void *b)
{
	const locentry_t	*x = a, *y = b;
	int					c = strcmp (x->key, y->key);

	return c ? c : x->key < y->key ? -1 : x->key > y->key;
}

// the UTF-8 the file has as Quake's characters (it is ASCII but for a few
// quotes and the like)
static void LOC_FromUTF8 (char *s)
{
	unsigned char	*in = (unsigned char *)s;
	char			*out = s;
	unsigned		c;
	int				extra;

	while (*in)
	{
		c = *in++;
		if (c < 0x80)
		{
			*out++ = c;
			continue;
		}
		extra = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0;
		c &= 0x3f >> extra;
		while (extra-- > 0 && (*in & 0xc0) == 0x80)
			c = (c << 6) | (*in++ & 0x3f);
		switch (c)
		{
		case 0x2018: case 0x2019:	*out++ = '\''; break;
		case 0x201c: case 0x201d:	*out++ = '"'; break;
		case 0x2013: case 0x2014:	*out++ = '-'; break;
		case 0x00a0:				*out++ = ' '; break;
		default:					break;	// (none Quake's font has)
		}
	}
	*out = 0;
}

// one line's key and text, both in place (the text unescaped); false if it
// is none
static qboolean LOC_ParseLine (char *line, char **key, char **text)
{
	char	*p = line, *out, *end;

	while (*p == ' ' || *p == '\t')
		p++;
	if (!*p || *p == '/')
		return false;
	*key = p;
	while (*p && *p != ' ' && *p != '\t' && *p != '=')
		p++;
	end = p;
	while (*p == ' ' || *p == '\t')
		p++;
	if (*p++ != '=')
		return false;	// (a <platform list>: another platform's)
	*end = 0;
	while (*p == ' ' || *p == '\t')
		p++;
	if (*p++ != '"')
		return false;
	*text = out = p;
	for ( ; *p && *p != '"' ; p++)
	{
		if (*p == '\\' && p[1])
		{
			p++;
			*out++ = *p == 'n' ? '\n' : *p == 't' ? '\t' : *p;
		}
		else
			*out++ = *p;
	}
	*out = 0;
	LOC_FromUTF8 (*text);
	return true;
}

void LOC_Init (void)
{
	char	*file, *line, *next, *key, *text;
	int		lines, i;

	file = (char *)COM_LoadHunkFile ("localization/loc_english.txt");
	if (!file)
		return;
	if ((byte)file[0] == 0xef && (byte)file[1] == 0xbb && (byte)file[2] == 0xbf)
		file += 3;	// (a UTF-8 byte order mark)

	lines = 1;
	for (i = 0 ; file[i] ; i++)
		if (file[i] == '\n')
			lines++;
	loc_entries = Hunk_AllocName (lines * sizeof(*loc_entries), "loc");

	for (line = file ; line ; line = next)
	{
		next = strchr (line, '\n');
		if (next)
			*next++ = 0;
		i = strlen (line);
		if (i && line[i-1] == '\r')
			line[i-1] = 0;
		if (LOC_ParseLine (line, &key, &text))
		{
			loc_entries[loc_count].key = key;
			loc_entries[loc_count].text = text;
			loc_count++;
		}
	}
	qsort (loc_entries, loc_count, sizeof(*loc_entries), LOC_CompareSort);
	Con_Printf ("%i texts in localization/loc_english.txt\n", loc_count);
}

const char *LOC_GetString (const char *s)
{
	locentry_t	want, *found;

	if (!s || s[0] != '$' || !loc_count)
		return s;
	want.key = s + 1;
	found = bsearch (&want, loc_entries, loc_count, sizeof(*loc_entries), LOC_Compare);
	if (!found)
		return s;
	while (found > loc_entries && !strcmp (found[-1].key, found->key))
		found--;	// (the file's first)
	return found->text;
}

qboolean LOC_HasPlaceholders (const char *s)
{
	if (!loc_count)
		return false;	// (no 2021 data: the text as it is, "{}" and all)
	for ( ; *s ; s++)
		if (s[0] == '{' && (s[1] == '}' || (s[1] >= '0' && s[1] <= '9' && s[2] == '}')))
			return true;
	return false;
}

int LOC_Format (const char *format, const char **args, int count, char *out, int size)
{
	const char	*p, *arg;
	int			len = 0, next = 0, n;

	if (size <= 0)
		return 0;
	for (p = format ; *p && len < size - 1 ; p++)
	{
		arg = NULL;
		if (p[0] == '{' && p[1] == '}')
		{
			n = next++;
			p += 1;
			arg = n < count ? LOC_GetString (args[n]) : "";
		}
		else if (p[0] == '{' && p[1] >= '0' && p[1] <= '9' && p[2] == '}')
		{
			n = p[1] - '0';
			p += 2;
			arg = n < count ? LOC_GetString (args[n]) : "";
		}
		if (!arg)
		{
			out[len++] = *p;
			continue;
		}
		while (*arg && len < size - 1)
			out[len++] = *arg++;
	}
	out[len] = 0;
	return len;
}
