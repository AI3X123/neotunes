// Alexander Loff
// 12/09/2026
// Simple library for neotunes
// Function naming convention is lib_<purpose>

/*
 * This is neotunes, a terminal music player written in C.
 * Copyright (C) 2026  Alexander Loff
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "neotunes.h"
#include <stdlib.h>
#include <string.h>

#define library_resize_multiplier 1.25

// Space for a library is dynamically allocated, a library is created, and a pointer to that library is returned.
// The string array that songs points to is set to NULL. This is to make it hard to forget to remove a dangling pointer. songs is intended to be passed in as &songs, where songs is a char array from the caller.
// The library returned by this function should be deleted with the lib_del function
struct MusicLibrary* lib_new(char*** songs, size_t num_songs) {
	// Put a library on the heap
	struct MusicLibrary* library = malloc(sizeof(struct MusicLibrary));
	if (library == NULL) {
		perror(MEM_ALLOC_ERR);
		exit(1);
	}

	// Initialize the library's data
	library->num_songs = num_songs;
	library->songs=*songs;
	library->original_num_songs = num_songs; // This is needed for delete due to the arena allocation of the first `original_num_songs` songs. All songs at index at least `original_num_songs` need to be freed individually, the entire block pointed to by songs[0] needs to be freed, and songs itself needs to be freed, and the library itself needs to be freed.

	// Remove a dangling pointer;
	*songs = NULL;
	// Return a pointer to the library
	return library;
}

// Delete the library and free its memory
void lib_del(struct MusicLibrary* library) {
	// Free songs that have been added since Initialization
	for (size_t i = library->original_num_songs; i<library->num_songs; i++) {
		free(library->songs[i]);
	}
	// Free songs originally in the library
	free(library->songs[0]);
	// Free the rest
	free(library->songs);
	free(library);
}

// Reallocates the space for the library's songs to have a larger capacity
void lib_resize(struct MusicLibrary* library) {
	library->capacity *= library_resize_multiplier;
	library->songs = realloc(library->songs, library->capacity);
}

// Append a song to the library
void lib_add(struct MusicLibrary* library, const char* song) {
	// If the library is full, resize it
	if (library->num_songs >= library->capacity) {
		lib_resize(library);
	}

	// Allocate space for the songspath
	char* song_cpy = malloc(sizeof(char) * (strlen(song) + 1));
	strcpy(song_cpy, song); // strncpy? I hardly know 'er!

	// Add the song
	library->songs[library->num_songs] = song_cpy;
	library->num_songs++;
}

// This won't work because a memory leak will occur. I think that I just need to remove my arena-allocation stuff during the library initialization. Very sad, but should make everything simpler and easier to work with.
// void lib_remove(struct MusicLibrary* library, const char* song) {
// 	for (size_t i = 0; i<library->num_songs; i++) {
// 		if (strcmp(library->songs[i], song) == 0) {
// 			if (i >= library->original_num_songs)
// 			free(library->songs[i]);
// 		}
// 	}
// }
