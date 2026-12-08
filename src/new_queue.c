// // Alexander Loff
// // 10/13/2026
// // Simple array queue for the neotunes music queue
// // Function naming convention is q<purpose>
//
// /*
//  * This is neotunes, a terminal music player written in C.
//  * Copyright (C) 2026  Alexander Loff
//  *
//  * This program is free software: you can redistribute it and/or modify
//  * it under the terms of the GNU General Public License as published by
//  * the Free Software Foundation, either version 3 of the License, or
//  * (at your option) any later version.
//  *
//  * This program is distributed in the hope that it will be useful,
//  * but WITHOUT ANY WARRANTY; without even the implied warranty of
//  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  * GNU General Public License for more details.
//  *
//  * You should have received a copy of the GNU General Public License
//  * along with this program.  If not, see <https://www.gnu.org/licenses/>.
//  */
//
// #include <stddef.h>
// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include "neotunes.h"
//
// // struct QueueSong {
// // 	char* song_path;
// // 	struct QueueSong* next;
// // 	struct QueueSong* prev;
// // };
// //
// // struct MusicQueue {
// // 	struct QueueSong* head;
// // 	struct QueueSong* next;
// // 	struct QueueSong* tail;
// // };
//
// // Space for a queue is dynamically allocated, a queue is created, and a pointer to that queue is returned.
// // The queue returned by this function should be deleted with the qdel function
// struct MusicQueue* qnew() {
// 	// Put a queue on the heap
// 	struct MusicQueue* queue = malloc(sizeof(struct MusicQueue));
// 	if (queue == NULL) {
// 		perror(MEM_ALLOC_ERR);
// 		exit(1);
// 	}
//
// 	// Initialize the queue's data
// 	queue->head = NULL;
// 	queue->next = NULL;
// 	queue->tail = NULL;
//
// 	// Return a pointer to the queue
// 	return queue;
// }
//
// // Delete the queue and free its memory
// void qdel(struct MusicQueue* queue) {
// 	// free queue->head and all following nodes and the path strings that they store
// 	struct QueueSong* queue_song = queue->head;
// 	struct QueueSong* next_queue_song = NULL;
// 	while (queue_song != NULL) {
// 		next_queue_song = queue_song->next;
// 		free(queue_song->song_path);
// 		free(queue_song);
// 		queue_song = next_queue_song;
// 	}
//
// 	// free queue
// 	free(queue);
// }
//
// // Append a song to the queue
// // "song" needs to point to a character array that will not be modified for the duration of the queue's use
// void qadd(struct MusicQueue *queue, char* song) {
// 	// Create a new node
// 	struct QueueSong* to_add = malloc(sizeof(struct QueueSong));
//
// 	// Make sure that head is pointing to the correct item
// 	if (queue->head == queue->next) {
// 		queue->head = to_add;
// 	}
//
// 	// Make the linked list happy
// 	to_add->prev = queue->tail;
// 	to_add->next = NULL;
// 	to_add->prev->next = to_add;
// 	queue->tail = to_add;
//
// 	// Copy the song path into the new node
// 	size_t song_len = strlen(song);
// 	to_add->song_path = malloc(song_len + 1);
// 	strcpy(to_add->song_path, song); // strncpy? I hardly know 'er!
// }
//
// // Add a song to the queue immediately after the currently playing song
// // "song" needs to point to a character array that will not be modified for the duration of the queue's use
// void qaddnext(struct MusicQueue *queue, char* song) {
// 	// Exception case
// 	if (queue->next == NULL) {
// 		qadd(queue, song);
// 		return;
// 	}
//
// 	// Create a new node
// 	struct QueueSong* to_add = malloc(sizeof(struct QueueSong));
//
// 	// Make sure that head is pointing to the correct item
// 	if (queue->head == queue->next) {
// 		queue->head = to_add;
// 	}
//
// 	// Make the linked list happy
// 	to_add->prev = queue->next->prev;
// 	to_add->next = queue->next;
// 	to_add->prev->next = to_add;
// 	to_add->next->prev = to_add;
// 	queue->next = to_add;
//
// 	// Copy the song path into the new node
// 	size_t song_len = strlen(song);
// 	to_add->song_path = malloc(song_len + 1);
// 	strcpy(to_add->song_path, song); // strncpy? I hardly know 'er!
// }
//
// // Advance the queue and return the next song to play
// char* qpop(struct MusicQueue *queue) {
// 	// Case where there is no next item
// 	if (queue->next == NULL) {
// 		return NULL;
// 	}
//
// 	// Pop it
// 	char* to_return = queue->next->song_path;
// 	queue->next = queue->next->next;
// 	return to_return;
// }
//
// // Nothing after this line is guarenteed to work properly
//
// // void move_play_back(struct MusicQueue *queue) {
// // 	if(queue->skip > 0) {
// // 		queue->skip--;
// // 	}
// // }
// // void move_play(struct MusicQueue *queue) {
// // 	if (queue->skip < queue->num_added) {
// // 		queue->skip++;
// // 	}
// // }
// // void del_cur(struct MusicQueue *queue) {
// // 	// Shift entries up the array
// // 	for (size_t i = queue->skip - 1; i < queue->num_added - 1; i++) {
// // 		queue->allocated[i] = queue->allocated[i + 1];
// // 	}
// //
// // 	queue->num_added--;
// // }
// //
// // // This will get clunky when pausing is implemented. I don't like that this requires queue.c to care about the state of neotunes.c in a specific, non-util-like way. Probably will rewrite later.
// // void back(struct MusicQueue *queue, int now_playing) {
// // 	if (now_playing) {
// // 		if (queue->skip >= 2) {
// // 			queue->skip -= 2;
// // 		} else if (queue->skip >= 1) {
// // 			queue->skip -= 1;
// // 		}
// // 	} else {
// // 		if (queue->skip >= 1) {
// // 			queue->skip -= 1;
// // 		}
// // 	}
// // }
