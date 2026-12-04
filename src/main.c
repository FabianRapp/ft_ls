#include <libft.h>
#include "ft_ls.h"
#include <sys/types.h>
#include <dirent.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

static inline int max(int a, int b) {
	return a > b ? a : b;
}

/*
 * todo:
 * [ ] Malloc checks
 * [ ] figure out recursive error handling
 * [ ] Generell error handling ..
*/

int handle_dir(t_main *data, const char *path);

static void apply_sort(t_main *data, struct my_dir_ent* sub_files, int sub_file_count) {
	if (data->modes.reverse && !data->modes.time) {
		ft_sort(sub_files, sizeof(struct my_dir_ent), sub_file_count, cmp_dir_entry_reverse);
	} else if (!data->modes.reverse && data->modes.time) {
		ft_sort(sub_files, sizeof(struct my_dir_ent), sub_file_count, cmp_dir_entry_time);
	} else if (data->modes.reverse && data->modes.time) {
		ft_sort(sub_files, sizeof(struct my_dir_ent), sub_file_count, cmp_dir_entry_time_reverse);
	} else /*(!modes.reverse && !modes.time) */ {
		ft_sort(sub_files, sizeof(struct my_dir_ent), sub_file_count, cmp_dir_entry);
	}
}

// returns non 0 on hard error
int output_dir(t_main *data, struct dir_content *content, const char *path) {
	if (!content->sub_file_count) {
		return 0;
	}
	data->printed = true;
	apply_sort(data, content->sub_files, content->sub_file_count);

	int recursisive_dir_count = 0;

	for (int i = 0; i < content->sub_file_count; i++) {
		struct my_dir_ent *item = content->sub_files + i;
		if (item->dirent.d_name[0] == '.' && !data->modes.all) {
			continue ;
		}
		char *file_path = get_sub_path(path, item->dirent.d_name);
		if (!file_path) {
			ft_fprintf(2, "ft_ls: error '%s': %s\n", path, strerror(errno));
			data->exit_status = 2;
			return -1;
		}
		print_info(data, file_path, item->dirent.d_name, item->stats, &content->widths);
		free(file_path);
		bool dir_should_be_added_recursivly = data->modes.recursive
			&& S_ISDIR(item->stats.st_mode)
			&& ft_strcmp(item->dirent.d_name, ".")
			&& ft_strcmp(item->dirent.d_name, "..");
		if (dir_should_be_added_recursivly) {
			if (i != recursisive_dir_count) {
				dyn_arr_add_save((void**)&content->sub_files, item, recursisive_dir_count++); //  allocation was already done and can not fail
			} else {
				recursisive_dir_count++;
			}
		}
	}

	for (int i = 0; i < recursisive_dir_count; i++) {
		struct my_dir_ent *item = content->sub_files + i;
		char *rec_dir = get_sub_path(path, item->dirent.d_name);
		if (!rec_dir) {
			ft_fprintf(2, "ft_ls: error '%s': %s\n", path, strerror(errno));
			data->exit_status = 2;
			return -1;
		}
		if (handle_dir(data, rec_dir)) {
			free(rec_dir);
			return -1;
		}
		free(rec_dir);
	}
	return 0;
}

// returns non 0 on hard error
int handle_dir(t_main *data, const char *path) {
	DIR *dir = opendir(path); // ["src/main.c", "src/cmp_utils.c""src/init_exit.c""src/print_info.c""src/utils.c" can fail
	if (dir == NULL) {
		ft_fprintf(2, "ft_ls: cannot open directory '%s': %s\n", path, strerror(errno));
		if (data->modes.recursive) {
			data->exit_status = max(1, data->exit_status);
		} else {
			data->exit_status = 2;
		}
		return 0;
	}
	if (data->printed) {
		ft_printf("\n");
	}
	if (data->modes.recursive || data->printed || data->path_count > 1) {
		ft_printf("%s:\n", path);
		data->printed = true;
	}
	struct my_dir_ent* sub_files = (struct my_dir_ent*)dyn_arr_init(sizeof(struct my_dir_ent), 24); // can fail
	if (!sub_files) {
		ft_fprintf(2, "ft_ls: error '%s': %s\n", path, strerror(errno));
		data->exit_status = 2;
		closedir(dir);
		return -1;
	}

	int sub_file_count = 0;

	size_t blocks_used_by_dir = 0;

	struct col_widths widths = {0};

	for (struct dirent *content = readdir(dir); content != NULL; content = readdir(dir)) {
		if (content->d_name[0] == '.' && !data->modes.all) {
			continue;
		}

		/*Even though struct dirent is of a certain sice, it is not guaranteed
		 * that the full struct is allocated. For short file names the allocation
		 * might be smaller, which leads to segaults in dyn_arr_add_save. */
		struct my_dir_ent local;
		ft_memcpy(&local.dirent, content, content->d_reclen);
		if (data->modes.Long || data->modes.time || data->modes.recursive) {
			char *sub_file_path = get_sub_path(path, local.dirent.d_name);// can fail
			if (!sub_file_path) {
				data->exit_status = 2;
				ft_fprintf(2, "ft_ls: error '%s': %s\n", path, strerror(errno));
				dyn_arr_free((void**)(&sub_files));
				closedir(dir);
				return -1;
			}

			if (lstat(sub_file_path, &local.stats) != 0) {
				data->exit_status = 2;
				ft_fprintf(2, "ft_ls: error '%s': %s\n", local.dirent.d_name, strerror(errno));
				free(sub_file_path);
				continue ;
			}
			update_widths(&widths, &local.stats);

			blocks_used_by_dir += local.stats.st_blocks;
			free(sub_file_path);
		}

		if (dyn_arr_add_save((void**)(&sub_files), (void*)(&local), sub_file_count++)) {
			data->exit_status = 2;
			ft_fprintf(2, "ft_ls: error '%s': %s\n", path, strerror(errno));
			dyn_arr_free((void**)(&sub_files));
			closedir(dir);
			return -1;
		}
	}
	closedir(dir);

	struct dir_content content = {
		.widths = widths,
		.sub_file_count = sub_file_count,
		.sub_files = sub_files,
	};

	if (data->modes.Long) {
		ft_printf("total %llu\n", (unsigned long long)(blocks_used_by_dir / 2));
	}

	int ret = output_dir(data, &content, path);
	dyn_arr_free((void**)(&content.sub_files));
	return ret;
}

bool treat_as_directory(t_main *data, struct stat stats, const char *path) {
	if (S_ISDIR(stats.st_mode)) {
		return true;
	}
	if (S_ISLNK(stats.st_mode) && !data->modes.Long) {
		struct stat link_target;
		if (stat(path, &link_target) < 0) {
			return false;
		}
		if (S_ISDIR(link_target.st_mode)) {
			return true;
		}
	}
	return false;
}

// gives errors on arguemts and collects the column widths of argument files
void first_pass(t_main *data, const char *path, struct col_widths *widths) {
	struct stat stats;

	if (lstat(path, &stats) < 0) {
		ft_fprintf(2, "ft_ls: cannot access '%s': %s\n", path, strerror(errno));
		data->exit_status = 2;
		return ;
	}
	if (treat_as_directory(data, stats, path)) {
		return ;
	}
	update_widths(widths, &stats);
}

void filter_non_dirs(t_main *data, const char *path, const struct col_widths *widths) {
	struct stat stats;

	if (lstat(path, &stats) < 0) {
		return ;
	}
	if (treat_as_directory(data, stats, path)) {
		return ;
	}

	print_info(data, path, path, stats, widths);
}

// returns non 0 on fatal error
int filter_dirs(t_main *data, const char *path) {
	struct stat stats;
	if (lstat(path, &stats) < 0) {
		return 0;
	}
	if (treat_as_directory(data, stats, path)) {
		return handle_dir(data, path);
	}
	return 0;
}

int main(int ac, char **av) {
	t_main data = {.paths = NULL, .path_count = 0, .modes = {{0}}, .exit_status=0,.printed=false};

	int init_ret = init(ac, av, &data);
	if (init_ret) {
		return init_ret;
	}

	if (data.modes.reverse && !data.modes.time) {
		ft_sort(data.paths + 0, sizeof(char *), data.path_count, cmp_paths_reverse);
	} else if (!data.modes.reverse && data.modes.time) {
		ft_sort(data.paths + 0, sizeof(char *), data.path_count, cmp_paths_time);
	} else if (data.modes.reverse && data.modes.time) {
		ft_sort(data.paths + 0, sizeof(char *), data.path_count, cmp_paths_time_reverse);
	} else /*(!modes.reverse && !modes.time) */ {
		ft_sort(data.paths + 0, sizeof(char *), data.path_count, cmp_paths);
	}

	struct col_widths widths = {0};
	int i =0;
	while (i < data.path_count) {
		first_pass(&data, data.paths[i], &widths);
		i++;
	}
	i = 0;
	while (i < data.path_count) {
		filter_non_dirs(&data, data.paths[i], &widths);
		i++;
	}

	i =0;
	while (i < data.path_count) {
		if (filter_dirs(&data, data.paths[i])) {
			break ;
		}
		i++;
	}
	cleanup_and_exit(&data, NULL, data.exit_status);
}

