#ifndef FT_LS_H
# define FT_LS_H

#include <libft.h>
#include <dirent.h>
#include <sys/stat.h>

//-l     use a long listing format
//       -R, --recursive //list subdirectories recursively
//-a, --all //do not ignore entries starting with .
//-t     sort by time, newest first; see --time
//-r, --reverse //reverse order while sorting

#include <stdint.h>

// column widths of one -l listing
struct col_widths {
	int size;
};

struct dir_content {
	struct col_widths widths;
	struct my_dir_ent* sub_files;
	int sub_file_count;
};

typedef union u_modes {
	struct {
		uint8_t Long      : 1;
		uint8_t recursive : 1;
		uint8_t all       : 1;
		uint8_t reverse   : 1;
		uint8_t time      : 1;
	};
	uint8_t bits;
} t_modes;

struct my_dir_ent {
	struct dirent dirent;
	struct stat stats;
};

typedef struct s_main {
	char **paths;
	int path_count;
	t_modes modes;
	int exit_status; // used only for not hard faults
	bool printed;
} t_main;


// cmp_utils.c
bool cmp_paths(const void *a, const void *b);
bool cmp_paths_reverse(const void *a, const void *b);
bool cmp_paths_time(const void *a, const void *b);
bool cmp_paths_time_reverse(const void *a, const void *b);
bool cmp_dir_entry(const void *a, const void *b);
bool cmp_dir_entry_reverse(const void *a, const void *b);
bool cmp_dir_entry_time(const void *a, const void *b);
bool cmp_dir_entry_time_reverse(const void *a, const void *b);

// to_str_utils.c


// init_exit.c
int init(int ac, char **av, t_main *data);
__attribute__((noreturn)) void cleanup_and_exit(t_main *data, char *reason, int status);

// print_info.c
void print_info(t_main *data, const char *path, const char *display_name, struct stat stats, const struct col_widths *widths);
void update_widths(struct col_widths *widths, const struct stat *stats);

// utils.c
char *get_sub_path(const char *path, const char *sub_name);

#endif
