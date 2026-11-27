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
typedef enum {
	PATH,
	LONG,
	RECURSIVE,
	ALL,
	REVERSE,
	TIME,
} t_args_type;

typedef struct s_modes {
	unsigned Long : 1;
	unsigned recursive : 1;
	unsigned all : 1;
	unsigned reverse : 1;
	unsigned time : 1;
} t_modes;

struct my_dir_ent {
	struct dirent dirent;
	struct stat stats;
};

typedef struct s_main {
	char **paths;
	int path_count;
	t_modes modes;
} t_main;


// cmp_utils.c
bool cmp_paths(const void *a, const void *b);
bool cmp_paths_reverse(const void *a, const void *b);
bool cmp_dir_entry(const void *a, const void *b);
bool cmp_dir_entry_reverse(const void *a, const void *b);
bool cmp_dir_entry_time(const void *a, const void *b);
bool cmp_dir_entry_time_reverse(const void *a, const void *b);

// to_str_utils.c
const char *to_str_args_type(t_args_type type);

#endif
