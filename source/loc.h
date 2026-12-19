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
// loc.h -- the 2021 release's text: its QuakeC and maps print "$key"s, the
// words in localization/loc_english.txt

// read localization/loc_english.txt, if the game has one (once, at startup:
// it stays on the hunk)
void LOC_Init (void);

// the text of a "$key" (the string itself if it is no key, or not one the
// file has)
const char *LOC_GetString (const char *s);

// a text with "{}" / "{0}".."{9}" in it filled in from args (each one's own
// text, if it is a key): returns the length written to out
int LOC_Format (const char *format, const char **args, int count, char *out, int size);

// does a text have something LOC_Format fills in
qboolean LOC_HasPlaceholders (const char *s);
