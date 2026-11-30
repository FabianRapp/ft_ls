#include "ft_ls.h"
#include <time.h>
#include <pwd.h>
#include <grp.h>

static inline char get_file_type(struct stat stats) {
	if (S_ISREG(stats.st_mode)) {
		return '-';
	} else if (S_ISDIR(stats.st_mode)) {
		return 'd';
	} else if (S_ISLNK(stats.st_mode)) {
		return 'l';
	} else if (S_ISCHR(stats.st_mode)) {
		return 'c';
	} else if (S_ISBLK(stats.st_mode)) {
		return 'b';
	} else if (S_ISFIFO(stats.st_mode)) {
		return 'p'; // pipe
	} else {
		// lstat returns something that does not make sense
		return '-';
	}
}

#ifndef FILL_MODE_BIT
#define FILL_MODE_BIT(modes, mask, target_dest, charecter) \
	do {\
		if ((modes) & (mask)) { \
			target_dest = (charecter); \
		} else {\
			target_dest = '-';\
		}\
	} while (0)
#endif //FILL_MODE_BIT

static inline void fill_mode_str(struct stat stats, char mode_str[11]) {
	mode_str[0] = get_file_type(stats);
	FILL_MODE_BIT(stats.st_mode, S_IRUSR, mode_str[1], 'r');
	FILL_MODE_BIT(stats.st_mode, S_IWUSR, mode_str[2], 'w');
	FILL_MODE_BIT(stats.st_mode, S_IXUSR, mode_str[3], 'x');

	FILL_MODE_BIT(stats.st_mode, S_IRGRP, mode_str[4], 'r');
	FILL_MODE_BIT(stats.st_mode, S_IWGRP, mode_str[5], 'w');
	FILL_MODE_BIT(stats.st_mode, S_IXGRP, mode_str[6], 'x');

	FILL_MODE_BIT(stats.st_mode, S_IROTH, mode_str[7], 'r');
	FILL_MODE_BIT(stats.st_mode, S_IWOTH, mode_str[8], 'w');
	FILL_MODE_BIT(stats.st_mode, S_IXOTH, mode_str[9], 'x');

	mode_str[10] = 0;
}

//todo: long format
//todo: needs to take max size of the files in the dir
void print_info(t_main *data, const char *name, struct stat stats, size_t max_file_size_in_dir) {
	data->printed = true;
	if (!data->modes.Long) {
		if (S_ISLNK(stats.st_mode)) {
			char *buf = malloc(stats.st_size + 1);
			if (!buf) {
				//...
			}
			//todo: needs path
			//readlink(, buf, stats.st_size + 1);
			free(buf);
		} else {
			ft_printf("%s\n", name);
		}
		return ;
	}
	//char *file_path = get_sub_dir_path(path, name); // todo: this was allready allocted and freed before, could be only alloced before
	//if (!file_path) {
	//	//todo: error etc..
	//	return ;
	//}

	char mode_str[11];

	fill_mode_str(stats, mode_str);

	struct passwd *owner_data = getpwuid(stats.st_uid);
	struct group *group_data = getgrgid(stats.st_gid);
	


	stats.st_uid;// user id
	stats.st_gid;//group id
	stats.st_mode; // file type and mode

	ft_printf("%s %u %s %s %u",
		mode_str,
		stats.st_nlink,
		owner_data->pw_name,
		group_data->gr_name,
		stats.st_size
	);


	{ // time
		char *last_modified = ctime((time_t *)(&stats.st_mtim));
		while (*last_modified != ' ') {
			last_modified++;
		}
		int time_len = ft_strlen(last_modified);
		time_len -= 9; // -9: removes: newline, year spaces, column, seconds
		write(1, last_modified, time_len);
	}

	ft_printf(" %s", name);

	if (S_ISLNK(stats.st_mode)) {
		char *link_target_str = "placeholder_link_target";
		ft_printf(" -> %s", link_target_str);
	}
	ft_printf("\n");
	//free(file_path);
}
