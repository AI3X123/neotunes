// I am Alexander Loff. This is neotunes. Development started on 6 September 2026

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

#include <asm-generic/errno-base.h>
#include <ctype.h>
#include <curses.h>
#include <signal.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/poll.h>
#include <sys/select.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#ifdef __linux__
#	include <sys/inotify.h>
#	include <poll.h>
#	include <errno.h>
#endif
#include <argp.h>

#include "neotunes.h"

// For keybinds:
#define key_esc 27 // Quit search without playing
#define key_enter 10 // Play or quit search and play
#define backspace 8 // Backspace for search mode
#define backspace2 127 // Backspace for search mode (I don't remember why I made two of these)
#define ctrl(x) ((x) & 0x1f) // Matches what ncurses getch returns when a key (x) and ctrl are hit together (allegedly)

#define query_str_max_len 150 // For search mode

#include "bluetooth.h" // This contains the MAC address of my earbuds

#define MUSIC_DIR "XDG_MUSIC_DIR"

enum modes {
	NORMAL_MODE,
	JUMP_SET_MODE,
	SEARCH_MODE,
	COMMAND_MODE,
};

// Determine how deeply scrolled a window (LIBRARY) should be when a selected value changes
int determine_scroll_val(int target_select, int scroll_val, int window_height) {
	if (window_height < 5) {
		fprintf(stderr, "The window does not have sufficient height. Exiting now.\n");
		exit(1);
	}

	// Selection is edging down
	int forecasted_visually_selected = target_select - scroll_val;
	if (forecasted_visually_selected >= window_height - 2) {
		return target_select + 3 - window_height;
	}

	// Selection is at the very top of the list
	if (target_select <= 2) {
		return 0;
	}

	// Selection is edging up
	if (target_select < scroll_val + 2) {
		return target_select - 2;
	}

	// The selected value is not approaching an edge (it is bing chilling)
	return scroll_val;
}

int str_contains_case_insensitive(const char* str, const char* substr) {
	// Get lengths
	int str_len = strlen(str);
	int substr_len = strlen(substr);

	// Go through each possible position of str
	for (int i = 0; i <= str_len - substr_len; i++) {

		// Check if the next substr_len chars are substr
		int j;
		for (j = 0; j < substr_len; j++) {
			if (tolower(str[i + j]) != tolower(substr[j])) {
				break;
			}
		}

		// There's a match
		if (j == substr_len) {
			return 1;
		}
	}

	// There's no match
	return 0;
}

// Put a / between two paths
char* join_path(const char* path1, const char* path2) {
	// Get some lengths
	size_t path1_len = strlen(path1);
	size_t path2_len_with_null = strlen(path2) + 1;
	char* combined = malloc(sizeof(char) * (path1_len + 1 + path2_len_with_null));

	// Copy some stuff
	memcpy(combined, path1, path1_len);
	combined[path1_len] = '/';
	memcpy(combined + path1_len + 1, path2, path2_len_with_null);

	// Return a pointer to the combined path
	return combined;
}

// Handle exit stuff
void exit_handler(int signum) {
	// Restore terminal state and close ncurses
	keypad(stdscr, FALSE);
	echo();
	nocbreak();
	endwin();

	// Terminate child processes
	kill(0, SIGINT);
	wait(0);

	_Exit(signum);
}
void normal_exit_handler() {
	exit_handler(0);
}

int play_song(char* music_dir, char* song) {
	// Fork off the process to play the song
	int pid = fork();

	// Error check
	if (pid == -1) {
		perror(FORK_ERR);
		exit(1);
	}

	// Child process does an execlp into ffplay and plays the song
	if (pid == 0) {
		// Create an absolute path to the song (normally the result returned by join_path should be freed, but the memory of the current process is about to be overwritten by execlp anyways)
		char* combined_path = join_path(music_dir, song);

		// execlp into ffplay
		execlp("ffplay", "ffplay", "-nodisp", "-autoexit", "-loglevel", "quiet", "-nostats", "-hide_banner", combined_path, NULL);

		// Handle execlp failure
		perror("execlp failed");
		_Exit(127);
	}

	return pid;
}

const char* argp_program_version = "neotunes 1.0.1";
const char* argp_program_bug_address = "https://github.com/AI3X123/neotunes/issues/new";
const char doc[] = "To use neotunes, set the "MUSIC_DIR" environment variable to the directory in which neotunes is to look for mp3 files\n"; // TODO add keybindings to this
const struct argp argp = { .doc = doc };

int main(int argc, char** argv) {
	argp_parse(&argp, argc, argv, 0, 0, 0); // Handle --help and --version and such

	// music_dir should be very read only
	char* music_dir = getenv(MUSIC_DIR);
	if (music_dir == NULL) {
		fprintf(stderr, "The "MUSIC_DIR" environment variable must be set to the directory in which neotunes is to look for mp3 files\n");
		exit(1);
	}

	// Initialize some ncurses stuff
	// Setup the terminal and initscr (this is properly undone in the exit_handler)
	initscr();
	cbreak();
	noecho();
	keypad(stdscr, TRUE);

	// Create the pretty boxes around the windows
	WINDOW* outer_windows[NUM_WINDOWS];
	create_outer_windows(outer_windows);
	box_all_outer_windows(outer_windows);
	// Create the inner windows, which are the primary way of displaying information from this point forward
	WINDOW* windows[GETCH_TIMEOUT];
	create_inner_windows(windows, outer_windows);
	// Write the title of the application in the header window
	write_header(windows[HEADER]);
	// Make wgetch calls unblock the thread after 5 milliseconds
	wtimeout(windows[COMMAND], 5);

	// Setup the signal and exit handlers, which clean up child processes and such
	signal(SIGINT, exit_handler);
	atexit(normal_exit_handler);

	// Create data structures for songs
	char** original_songs; // This is set to NULL by library initialization (by design)
	int original_num_songs = list_directory_entries(music_dir, &original_songs);
	struct MusicLibrary* library = lib_new(&original_songs, original_num_songs);
	struct MusicQueue* queue = qnew();

	// Initialize variables for the TUI
	size_t selected = 0;
	size_t scroll_val = 0; // The lib window usually ain't tall enough for all songs; this prints the songs starting with the scroll_val'th song
	int library_window_height = getmaxy(windows[LIBRARY]);

	// Initialize a bunch of "state"

	enum modes mode = NORMAL_MODE;

	// State for JUMP_SET_MODE
	size_t jk_jump_distance = 1;

	// State for SEARCH_MODE
	char query_str[query_str_max_len] = { 0 };
	int next = 0;

	int music_player_pid = 0; // This should always be 0 if no song is playing

	// Connect to bluetooth device on startup
#ifdef BLUETOOTH_MAC_ADDRESS
	system("bluetoothctl connect " BLUETOOTH_MAC_ADDRESS " 2>&1 >/dev/null &");
#endif

	// List the songs in the library
	list_songs(library->num_songs, library->songs, scroll_val, selected, windows[LIBRARY]);

#ifdef __linux__
	// Initialize inotify
	int inotify_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
	if (inotify_fd < 0) {
		perror("Error initializing inotify with inotify_init1");
		exit(1);
	}

	// Create a watch
	int watch_fd = inotify_add_watch(inotify_fd, music_dir, IN_CREATE | IN_MOVED_TO | IN_MOVED_FROM | IN_DELETE);
	if (watch_fd < 0) {
		fprintf(stderr, "watch_fd is no good.");
		exit(1);
	}

	// Setup some variables to use with poll in the main control loop
	int num_fds = 1;
	struct pollfd fds[num_fds];
	fds[0].fd = inotify_fd;
	fds[0].events = POLLIN;
#endif

	while(1) {
		// check for child exit
		int child_status = waitpid(music_player_pid, NULL, WNOHANG);
		if (child_status == music_player_pid || (child_status == -1 && errno == EINTR)) {
			// Play a song if there is a song to be played
			char* song = qpop(queue);
			if (song != NULL) {
				music_player_pid = play_song(music_dir, song);
			} else {
				music_player_pid = 0;
			}

			// Draw the song name to the queue window
			print_queue(queue, windows[QUEUE], music_player_pid);
		}

#ifdef __linux__
		// check for new files in MUSIC_DIR
		int poll_num = poll(fds, 1, 0);
		if (poll_num < 0) {
			// If there is nothing to read, then continue; if something is borked, then exit
			if (errno == EINTR) {
				continue;
			}
			perror("poll borked");
			exit(1);
		} else if (poll_num > 0) {
			if (fds[0].revents & POLLIN) {
				// Read the event
				char event_buffer[1024] __attribute__ ((aligned(__alignof__(struct inotify_event)))); // This goofy "aligned" stuff makes the buffer get aligned on a boundary thing, which is allegedly optimal
				ssize_t size = read(inotify_fd, event_buffer, sizeof(event_buffer));
				if (size <= 0 && errno != EAGAIN) {
					perror("read");
					exit(1);
				}

				// Loop through the events read into event_buffer
				for (struct inotify_event* event = (struct inotify_event*) event_buffer; event < (struct inotify_event*)(event_buffer + size); event += sizeof(struct inotify_event) + event->len) {
					size_t name_len = strlen(event->name);

					// Process an event
					// fprintf(stderr, "an event has occurred from inotify\n");
					if (name_len >= 4 && strcmp(event->name + name_len - 4, ".mp3") == 0) {
						if (event->mask & (IN_CREATE | IN_MOVED_TO)) {
							// fprintf(stderr, "%s created in or moved into music dir.\n", event->name);
							lib_add(library, event->name);
							list_songs(library->num_songs, library->songs, scroll_val, selected, windows[LIBRARY]);
						} else if (event->mask & (IN_MOVED_FROM | IN_DELETE)) {
							// fprintf(stderr, "%s removed from or moved out of music dir.\n", event->name);
							lib_remove(library, event->name);
							list_songs(library->num_songs, library->songs, scroll_val, selected, windows[LIBRARY]);
							// Removing from the queue is too much work. If a nonexistent path ends up in the queue, then the execlp into ffplay will silently fail, and the queue will advance.
						}
					}
				}
			}
		}
#endif

		// Check for user key presses
		int key = wgetch(windows[COMMAND]);
		if (key == ERR) {
			continue;
		}

		// Redraw everything when the terminal window is resized by the user
		if (key == KEY_RESIZE) {
			redraw_windows(outer_windows, windows);
			library_window_height = getmaxy(windows[LIBRARY]);
			scroll_val = determine_scroll_val(selected, scroll_val, library_window_height);
			refill_windows(windows, library->num_songs, library->songs, scroll_val, selected, queue, music_player_pid);
			continue;
		}

		short activating = true; // This is used to allow changing modes during one keypress; this means that a keypress can do something and exit one mode, then cause an action in another mode.

		while(activating) {
			activating = false;

			// Process the key based on the mode
			switch (mode) {

				// Prefix j or k with a distance to jump
				case JUMP_SET_MODE:
				{
					// Increase the jk_jump_distance
					if ('0' <= key && key <= '9') {
						jk_jump_distance *= 10; // Shift left
						jk_jump_distance += (key - '0'); // Put the most recently pressed key in the one's place
						break;
					}

					// Reset state and exit JUMP_SET_MODE
					if (key != 'j' && key != 'k') {
						jk_jump_distance = 1;
					}
					mode = NORMAL_MODE;
					activating = true;
				}
				break;

				// Select items from the library
				case NORMAL_MODE:
				{

					// Do an action based on the key
					switch (key) {

						// Quit the application
						case 'q':
						{
							return 0;
						}
						break;

						// Jump down
						case 'j':
						case 'G':
						{
							selected = selected + jk_jump_distance;
							if (key == 'G' || selected >= library->num_songs) {
								selected = library->num_songs - 1;
							}

							scroll_val = determine_scroll_val(selected, scroll_val, library_window_height);

							list_songs(library->num_songs, library->songs, scroll_val, selected, windows[LIBRARY]);

							jk_jump_distance = 1;
						}
						break;

						// Jump up
						case 'k':
						case 'g':
						{
							if (key == 'g' || jk_jump_distance >= selected) {
								selected = 0;
							} else {
								selected = selected - jk_jump_distance;
							}

							scroll_val = determine_scroll_val(selected, scroll_val, library_window_height);

							list_songs(library->num_songs, library->songs, scroll_val, selected, windows[LIBRARY]);

							jk_jump_distance = 1;
						}
						break;

						// Add selected song to queue
						case 'p':
						case key_enter:
						case 'n':
						{
							// Add the selection to the queue
							if (key == 'n') {
								qaddnext(queue, library->songs[selected]);
							} else {
								qadd(queue, library->songs[selected]);
							}

							// Play a song if nothing is already playing
							if (music_player_pid == 0) {
								char* song = qpop(queue);
								music_player_pid = play_song(music_dir, song);
							}

							// Draw the song name to the queue window
							print_queue(queue, windows[QUEUE], music_player_pid);
						}
						break;

						// Skip the currently playing song
						case 's':
						{
							// Kill the music player
							if (music_player_pid) {
								kill(music_player_pid, SIGINT);
							}
						}
						break;

						// Stop the currently playing song and go back to the previous one
						// TODO make this beautifuller
						case 'b':
						{
							// Sets the queue 2 back (when the next iteration of the while loop processes that the child has been killed, it will play a new song, which will set the queue forwards 1)
							qback(queue, music_player_pid);

							if (music_player_pid) {
								// Kill the music player
								kill(music_player_pid, SIGINT);
							} else {
								char* song = qpop(queue);
								if (song != NULL) {
									music_player_pid = play_song(music_dir, song);

									// Draw the song name to the queue window
									print_queue(queue, windows[QUEUE], music_player_pid);
								}
							}
						}
						break;

						// Activate search mode
						case '/':
						{
							mode = SEARCH_MODE;
						}
						break;

#ifdef BLUETOOTH_MAC_ADDRESS
						// Connect to my earbuds
						case 't':
						{
							system("bluetoothctl connect " BLUETOOTH_MAC_ADDRESS " 2>&1 >/dev/null &");
						}
						break;
#endif

						// Initialize and enter JUMP_SET_MODE
						case '0': case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
						{
							// TODO could ungetch a 0, but that might be stupid.
							jk_jump_distance = key - '0';
							mode = JUMP_SET_MODE;
						}
						break;

						// All of the code from this line to the end of the code for NORMAL_MODE is garbage

						// Really crappy tools for manipulating the queue
						case 'h':
						{
							// Pretend to move what's playing without actually changing what's playing in order to manipulate the queue (must change current playing song back manually)
							qmove_play_back(queue);
							// Draw the song name to the queue window
							print_queue(queue, windows[QUEUE], music_player_pid);
						}
						break;
						case 'l':
						{
							// Pretend to move what's playing without actually changing what's playing in order to manipulate the queue (must change current playing song back manually)
							qmove_play(queue);
							// Draw the song name to the queue window
							print_queue(queue, windows[QUEUE], music_player_pid);
						}
						break;
						case 'd':
						{
							// completely wipe currently playing song from the queue
							qdel_cur(queue);
							print_queue(queue, windows[QUEUE], music_player_pid);
						}
						break;

						// Silent quit (eXit); doesn't stop the currently playing song
						case 'x':
						{
							// Restore terminal state and close ncurses
							keypad(stdscr, FALSE);
							echo();
							nocbreak();
							endwin();

							_Exit(0); // Don't let exit_handler fire
						}
						break;

						case ctrl('d'):
						{
							ungetch('j');
							ungetch('0');
							ungetch('5');
						}
						break;
						case ctrl('u'):
						{
							ungetch('k');
							ungetch('0');
							ungetch('5');
						}
						break;

						default: break; // This exists to make the compiler happy

					}

				}
				break;

				// Search the library
				case SEARCH_MODE:
				{
					// The way that this works is fine; wgetstr could be worth looking into (TODO), but wouldn't provide the same level of control that allows for things such as the '=' keybinding.

					if (key != key_enter && key != key_esc && key != '=') {

						// Modify the query_str
						if ((key == backspace || key == backspace2 || key == KEY_BACKSPACE) && next > 0) {
							query_str[--next] = '\0';
						} else if (next < query_str_max_len) {
							query_str[next++] = key;
						}

						// Write the query_str to the command window
						// TODO think about enabling ECHO in ncurses temporarily instead of using this
						replace_window_text(windows[COMMAND], query_str, next);

						// Go through each song and select the first one that matches query_str
						for (size_t i = 0; i<library->num_songs; i++) {
							if (str_contains_case_insensitive(library->songs[i], query_str)) {
								// Update the selection in the library window
								scroll_val = determine_scroll_val(selected = i, scroll_val, library_window_height);
								list_songs(library->num_songs, library->songs, scroll_val, selected, windows[LIBRARY]);
								break;
							}
						}

						break;
					}

					// Prepare to exit search mode

					// Queue all songs that match the query_str
					if (key == '=') {
						// Loop through all songs and queue each one that matches query_str
						for (size_t i = 0; i<library->num_songs; i++) {
							if (str_contains_case_insensitive(library->songs[i], query_str)) {
								// Queue the selection
								qadd(queue, library->songs[i]);
							}
						}

						// Play a song if nothing is already playing.
						if (music_player_pid == 0) {
							char* song = qpop(queue);
							if (song != NULL) {
								music_player_pid = play_song(music_dir, song);
							}
						}

						// Write the song names to the queue window
						print_queue(queue, windows[QUEUE], music_player_pid);
					}

					// Clear query_str from the command window
					memset(query_str, '\0', query_str_max_len);
					next = 0;
					replace_window_text(windows[COMMAND], query_str, next);

					// Queue the selected song
					if (key == key_enter) {
						mode = NORMAL_MODE;
						activating = true;
						break;
					}

					mode = NORMAL_MODE;
				}
				break;

				case COMMAND_MODE:
				{
					// This mode doesn't really need to exist yet
				}

				default: break; // This exists to make the compiler happy

			}
		}
	}

	// Everything in this block is a good practice; and a complete waste of time. The operating system will clean up for me. I am leaving these comments here as a reminder not to let something get borked if the code is rearranged later.
	// // free windows
	// for (int i = 0; i<NUM_WINDOWS; i++) {
	// 	delwin(windows[i]);
	// }
	// for (int i = 0; i<NUM_WINDOWS; i++) {
	// 	delwin(outer_windows[i]);
	// }
	// // free the queue and library
	// qdel(queue);
	// lib_del(library);

	return 0;
}
