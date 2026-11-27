#include "ft_ls.h"
#include <sys/stat.h>

bool cmp_paths(const void *a, const void *b) {
	char **a_ent = (char **)a;
	char **b_ent = (char **)b;
	return ft_strcmp(*a_ent, *b_ent) > 0;
}

bool cmp_paths_reverse(const void *a, const void *b) {
	char **a_ent = (char **)a;
	char **b_ent = (char **)b;
	return ft_strcmp(*a_ent, *b_ent) < 0;
}

bool cmp_paths_time(const void *a, const void *b) {
	struct stat stat_a;
	struct stat stat_b;
	char *a_path = *(char **)a;
	char *b_path = *(char **)b;

	int stat_ret;

	stat_ret = stat(a_path, &stat_a);
	stat_ret = stat(b_path, &stat_b);

	if (stat_a.st_mtim.tv_sec == stat_b.st_mtim.tv_sec) {
		if (stat_a.st_mtim.tv_nsec == stat_b.st_mtim.tv_nsec) {
			return cmp_paths(a, b);
		}
		return stat_a.st_mtim.tv_nsec < stat_b.st_mtim.tv_nsec;
	}
	return stat_a.st_mtim.tv_sec < stat_b.st_mtim.tv_sec;
}

bool cmp_paths_time_reverse(const void *a, const void *b) {
	struct stat stat_a;
	struct stat stat_b;
	char *a_path = *(char **)a;
	char *b_path = *(char **)b;

	int stat_ret;

	stat_ret = stat(a_path, &stat_a);
	stat_ret = stat(b_path, &stat_b);

	if (stat_a.st_mtim.tv_sec == stat_b.st_mtim.tv_sec) {
		if (stat_a.st_mtim.tv_nsec == stat_b.st_mtim.tv_nsec) {
			return cmp_paths_reverse(a, b);
		}
		return stat_a.st_mtim.tv_nsec > stat_b.st_mtim.tv_nsec;
	}
	return stat_a.st_mtim.tv_sec > stat_b.st_mtim.tv_sec;
}

bool cmp_dir_entry(const void *a, const void *b) {
	struct my_dir_ent *a_ent = (struct my_dir_ent *)a;
	struct my_dir_ent *b_ent = (struct my_dir_ent *)b;
	return ft_strcmp(a_ent->dirent.d_name, b_ent->dirent.d_name) > 0;
}

bool cmp_dir_entry_reverse(const void *a, const void *b) {
	struct my_dir_ent *a_ent = (struct my_dir_ent *)a;
	struct my_dir_ent *b_ent = (struct my_dir_ent *)b;
	return ft_strcmp(a_ent->dirent.d_name, b_ent->dirent.d_name) < 0;
}

bool cmp_dir_entry_time(const void *a, const void *b) {
	struct my_dir_ent *a_ent = (struct my_dir_ent *)a;
	struct my_dir_ent *b_ent = (struct my_dir_ent *)b;
	if (a_ent->stats.st_mtim.tv_sec == b_ent->stats.st_mtim.tv_sec) {
		if (a_ent->stats.st_mtim.tv_nsec == b_ent->stats.st_mtim.tv_nsec) {
			return cmp_dir_entry(a, b);
		}
		return a_ent->stats.st_mtim.tv_nsec < b_ent->stats.st_mtim.tv_nsec;
	}
	return a_ent->stats.st_mtim.tv_sec < b_ent->stats.st_mtim.tv_sec;
}

bool cmp_dir_entry_time_reverse(const void *a, const void *b) {
	struct my_dir_ent *a_ent = (struct my_dir_ent *)a;
	struct my_dir_ent *b_ent = (struct my_dir_ent *)b;
	if (a_ent->stats.st_mtim.tv_sec == b_ent->stats.st_mtim.tv_sec) {
		if (a_ent->stats.st_mtim.tv_nsec == b_ent->stats.st_mtim.tv_nsec) {
			return cmp_dir_entry_reverse(a, b);
		}
		return a_ent->stats.st_mtim.tv_nsec > b_ent->stats.st_mtim.tv_nsec;
	}
	return a_ent->stats.st_mtim.tv_sec > b_ent->stats.st_mtim.tv_sec;
}
