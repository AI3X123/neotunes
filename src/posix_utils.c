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

#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/*
 * This function enumerates directory_path to get all of the mp3 files in it. It then populates music_files with an array and returns the length of that array.
 * Every song needs to be freed, as well as the array itself.
 */
size_t list_directory_entries(char* directory_path, char*** music_files) {
	// Create a dynamic array
#	define initial_capacity 300
#	define resize_multiplier 5
	int capacity = initial_capacity;
	int num_songs = 0;
	*music_files = malloc(capacity * sizeof(char*));
	if (*music_files == NULL) {
		perror(MEM_ALLOC_ERR);
		exit(1);
	}

	// Open the directory
    DIR* dir = opendir(directory_path);
    if (dir == NULL) {
		perror(DIR_OPEN_ERR);
		exit(1);
    }

	// Begin enumerating each file
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
		// Extract basic file information
		char* filename = entry->d_name;
		int filetype = entry->d_type;
		int filename_len = strlen(filename);

		// Skip directories, other non-regular files, hidden files, and non-mp3 files
		if (filetype != DT_REG || filename[0] == '.' || filename_len < 4 || strcmp(filename + filename_len - 4, ".mp3")) {
            continue;
		}

		// Reallocate if there is insufficient space
		if (++num_songs > capacity) {
			capacity *= resize_multiplier;
			*music_files = realloc(*music_files, capacity * sizeof(char*));
			if (*music_files == NULL) {
				perror(MEM_ALLOC_ERR);
				exit(1);
			}
		}

		// Allocate space for the song
		char* copy_filename = malloc((filename_len + 1) * sizeof(char));
		if (copy_filename == NULL) {
			perror(MEM_ALLOC_ERR);
			exit(1);
		}
		(*music_files)[num_songs - 1] = copy_filename;

		// Copy the filename to the allocated space
		strcpy(copy_filename, filename); // strncpy? I hardly know 'er!

	}

	// clean up
    closedir(dir);

	// The caller isn't told the actual capacity of the array at *music_files. If a caller treats num_songs like it's the capacity, everything will work out fine.
    return num_songs;
}

