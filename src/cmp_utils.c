#include "ft_ls.h"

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

// todo: tie
bool cmp_dir_entry_time(const void *a, const void *b) {
	struct my_dir_ent *a_ent = (struct my_dir_ent *)a;
	struct my_dir_ent *b_ent = (struct my_dir_ent *)b;
	if (a_ent->stats.st_mtim.tv_sec == b_ent->stats.st_mtim.tv_sec) {
		return a_ent->stats.st_mtim.tv_nsec < b_ent->stats.st_mtim.tv_nsec;
	}
	return a_ent->stats.st_mtim.tv_sec < b_ent->stats.st_mtim.tv_sec;
}

// todo: tie
bool cmp_dir_entry_time_reverse(const void *a, const void *b) {
	struct my_dir_ent *a_ent = (struct my_dir_ent *)a;
	struct my_dir_ent *b_ent = (struct my_dir_ent *)b;
	if (a_ent->stats.st_mtim.tv_sec == b_ent->stats.st_mtim.tv_sec) {
		return a_ent->stats.st_mtim.tv_nsec > b_ent->stats.st_mtim.tv_nsec;
	}
	return a_ent->stats.st_mtim.tv_sec > b_ent->stats.st_mtim.tv_sec;
}
