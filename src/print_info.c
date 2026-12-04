#include "ft_ls.h"
#include "libft.h"
#include <time.h>
#include <pwd.h>
#include <grp.h>
#include <sys/xattr.h>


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
	} else if (S_ISSOCK(stats.st_mode)) {
		return 's';
	} else {
		// lstat returns something that does not make sense
		return '-';
	}
}

#ifndef FILL_MODE_BIT
#define FILL_MODE_BIT(modes, mask, target_dest, charecter, default_charecter) \
	do {\
		if ((modes) & (mask)) { \
			target_dest = (charecter); \
		} else {\
			target_dest = default_charecter;\
		}\
	} while (0)
#endif //FILL_MODE_BIT

static inline void fill_mode_str(struct stat stats, char mode_str[11]) {
	mode_str[0] = get_file_type(stats);
	FILL_MODE_BIT(stats.st_mode, S_IRUSR, mode_str[1], 'r', '-');
	FILL_MODE_BIT(stats.st_mode, S_IWUSR, mode_str[2], 'w', '-');
	FILL_MODE_BIT(stats.st_mode, S_IXUSR, mode_str[3], 'x', '-');

	FILL_MODE_BIT(stats.st_mode, S_IRGRP, mode_str[4], 'r', '-');
	FILL_MODE_BIT(stats.st_mode, S_IWGRP, mode_str[5], 'w', '-');
	FILL_MODE_BIT(stats.st_mode, S_IXGRP, mode_str[6], 'x', '-');

	FILL_MODE_BIT(stats.st_mode, S_IROTH, mode_str[7], 'r', '-');
	FILL_MODE_BIT(stats.st_mode, S_IWOTH, mode_str[8], 'w', '-');
	FILL_MODE_BIT(stats.st_mode, S_IXOTH, mode_str[9], 'x', '-');


	char set_uid = (mode_str[3] == 'x') ? 's' : 'S';
	char set_gid = (mode_str[6] == 'x') ? 's' : 'S';
	char sticky = (mode_str[9] == 'x') ? 't' : 'T';

	FILL_MODE_BIT(stats.st_mode, S_ISUID, mode_str[3], set_uid, mode_str[3]);
	FILL_MODE_BIT(stats.st_mode, S_ISGID, mode_str[6], set_gid, mode_str[6]);
	FILL_MODE_BIT(stats.st_mode, S_ISVTX, mode_str[9], sticky, mode_str[9]);


	mode_str[10] = 0; // might be overwritten for ACL (bonus)
	mode_str[11] = 0;
}

// returns non 0 on soft error
int print_link_target(const char *path) {
	static char buf[PATH_MAX + 4 + 1] = " -> ";

	ssize_t readlink_ret = readlink(path, buf + 4, PATH_MAX);
	if (readlink_ret < 0) {
		ft_printf("\n");
		ft_fprintf(2, "ft_ls: cannot open file '%s': %s\n", path, strerror(errno));
		return -1;
	}
	buf[4 + readlink_ret] = 0;
	ft_printf("%s", buf);
	return 0;
}

static int digit_count(unsigned long long nb) {
	int count = 1;

	while (nb >= 10) {
		nb /= 10;
		count++;
	}
	return count;
}

static void put_padding(int count) {
	static const char padding[] = "                                ";

	while (count > 0) {
		int chunk = count > (int)sizeof(padding) - 1 ? (int)sizeof(padding) - 1 : count;
		ft_printf("%s", padding + sizeof(padding) - 1 - chunk);
		count -= chunk;
	}
}

static inline void print_size(char mode_str[12], struct stat stats, const struct col_widths *widths) {
	if (mode_str[0] == 'b' || mode_str[0] == 'c') {
		uint64_t dev = stats.st_rdev;
		uint64_t major_id = ((dev >> 32) & 0xfffff000) | ((dev >> 8) & 0xfff);
		uint64_t minor_id = ((dev >> 12) & 0xffffff00) | (dev & 0xff);
		ft_printf("%llu, %llu", (unsigned long long)major_id, (unsigned long long)minor_id);
	} else {
		put_padding(widths->size - digit_count(stats.st_size));
		ft_printf("%llu", (unsigned long long)stats.st_size);
	}
}

static inline void print_time(struct stat stats) {
	char *last_modified = ctime((time_t *)(&stats.st_mtim));
	int time_len = ft_strlen(last_modified);
	while (*last_modified != ' ') {
		last_modified++;
	}

	time_t now = time(NULL);
	if (now > stats.st_mtim.tv_sec + 15778476 || now < stats.st_mtim.tv_sec) {
		time_len -= 4;
		last_modified[time_len] = 0;
		char *year = ft_strrchr(last_modified, ' ');
		if (!year) {
			return; // does not make sense
		}
		ft_strcpy(year - 8, year);
		time_len -= 8;
	} else {
		// file was recently modified
		time_len -= 12; // removes: newline, year spaces, column, seconds
	}
	last_modified[time_len] = 0;
	ft_printf("%s", last_modified);
}

void update_widths(struct col_widths *widths, const struct stat *stats) {
	int size_width = digit_count(stats->st_size);

	if (size_width > widths->size) {
		widths->size = size_width;
	}
}

void print_info(t_main *data, const char *path, const char *display_name, struct stat stats, const struct col_widths *widths) {
	data->printed = true;
	if (!data->modes.Long) {
		ft_printf("%s\n", display_name);
		return ;
	}

	char mode_str[12];

	fill_mode_str(stats, mode_str);

	struct passwd *owner_data = getpwuid(stats.st_uid);
	struct group *group_data = getgrgid(stats.st_gid);

	ft_printf("%s ", mode_str);
	ft_printf("%llu ", (unsigned long long)stats.st_nlink);

	if (owner_data)
		ft_printf("%s ", owner_data->pw_name);
	else
		ft_printf("%u ", stats.st_uid);

	if (group_data)
		ft_printf("%s ", group_data->gr_name);
	else
		ft_printf("%u ", stats.st_gid);

	print_size(mode_str, stats, widths);

	print_time(stats);

	ft_printf(" %s", display_name);

	if (S_ISLNK(stats.st_mode)) {
		if (print_link_target(path)) {
			data->exit_status = 2;
			return ;
		}
	}
	ft_printf("\n");
}
