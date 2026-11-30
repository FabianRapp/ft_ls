#include <libft.h>
#include "ft_ls.h"
#include <sys/types.h>
#include <dirent.h>
#include <errno.h>
#include <assert.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

/*
 * todo:
 * [ ] Malloc checks
 * [ ] figure out recursive error handling
 * [ ] Generell error handling ..
*/

void handle_dir(t_main *data, const char *path);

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


void output_dir(t_main *data, struct dir_content *content, const char *path) {
	if (!content->sub_file_count) {
		return ;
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
			//todo: error: recursivly cleanup and then exit
		}
		print_info(data, file_path, item->dirent.d_name, item->stats, content->max_file_size_in_dir);
		free(file_path);
			//&& item->dirent.d_type == DT_DIR
		bool dir_should_be_added_recursivly = data->modes.recursive
			&& S_ISDIR(item->stats.st_mode)
			&& ft_strcmp(item->dirent.d_name, ".")
			&& ft_strcmp(item->dirent.d_name, "..");
		if (dir_should_be_added_recursivly) {
			if (i != recursisive_dir_count) {
				dyn_arr_add_save((void**)&content->sub_files, item,recursisive_dir_count++);
			} else {
				recursisive_dir_count++;
			}
		}
	}

	for (int i = 0; i < recursisive_dir_count; i++) {
		struct my_dir_ent *item = content->sub_files + i;
		char *rec_dir = get_sub_path(path, item->dirent.d_name);
		//todo: malloc err
		handle_dir(data, rec_dir);
		free(rec_dir);
	}
}

// todo: extract a handle file function
void handle_dir(t_main *data, const char *path) {
	DIR *dir = opendir(path);
	if (dir == NULL) {
		ft_fprintf(2, "ft_ls: cannot open directory '%s': %s\n", path, strerror(errno));
		return ;
	}
	if (data->printed) {
		ft_printf("\n");
	}
	if (data->modes.recursive || data->printed || data->path_count > 1) {
		ft_printf("%s:\n", path);
	}
	struct my_dir_ent* sub_files = (struct my_dir_ent*)dyn_arr_init(sizeof(struct my_dir_ent), 24);

	int sub_file_count = 0;
	size_t max_file_size_in_dir = 0; //todo: needs to be filles for -l

	size_t blocks_used_by_dir = 0;

	for (struct dirent *content = readdir(dir); content != NULL; content = readdir(dir)) {
		if (content->d_name[0] == '.' && !data->modes.all) {
			continue;
		}
		//ft_fprintf(2, "dir content: %s\n", content->d_name);

		/*Even though struct dirent is of a certain sice, it is not guaranteed
		 * that the full struct is allocated. For short file names the allocation
		 * might be smaller, which leads to segaults in dyn_arr_add_save. */
		struct my_dir_ent local;
		ft_memcpy(&local.dirent, content, content->d_reclen);
		if (data->modes.Long || data->modes.time || data->modes.recursive) {
			char *sub_file_path = get_sub_path(path, local.dirent.d_name);
			if (!sub_file_path) {
				//todo: error etc..
				return;
			}
			if (lstat(sub_file_path, &local.stats) != 0) {
				//todo: err handling
			}
			blocks_used_by_dir += local.stats.st_blocks;
			free(sub_file_path);
		}

		if (dyn_arr_add_save((void**)(&sub_files), (void*)(&local), sub_file_count++)) {

			ft_fprintf(2, "Malloc Error\n");
			closedir(dir);
			return ;
		}
	}
	closedir(dir);

	struct dir_content content = {
		.sub_file_count = sub_file_count,
		.sub_files = sub_files,
		.max_file_size_in_dir=max_file_size_in_dir,
	};

	if (data->modes.Long) {
		ft_printf("total %u\n", blocks_used_by_dir / 2);
	}

	output_dir(data, &content, path);
	dyn_arr_free((void**)(&content.sub_files));
}

void filter_non_existing(t_main *data, const char *path) {
	struct stat stat;
	if (lstat(path, &stat) < 0) {
		ft_fprintf(2, "ft_ls: cannot access '%s': %s\n", path, strerror(errno));
		data->exit_status = 2;
		return ;
	}
}

void filter_non_dirs(t_main *data, const char *path) {
	struct stat stats;
	if (lstat(path, &stats) < 0) {
		return ;
	}
	if (S_ISLNK(stats.st_mode) && !data->modes.Long) {
		struct stat link_target;
		stat(path, &link_target);
		if (S_ISDIR(link_target.st_mode)) {
			return ;
		}
	}
	if (S_ISDIR(stats.st_mode)) {
		return ;
	} else {
		size_t max_file_size_in_dir = 0; //todo: needs to be filles for -l
		print_info(data, path, path, stats, max_file_size_in_dir);
	}
}

void filter_dirs(t_main *data, const char *path) {
	struct stat stats;
	if (lstat(path, &stats) < 0) {
		return ;
	}
	if (S_ISLNK(stats.st_mode) && !data->modes.Long) {
		struct stat link_target;
		stat(path, &link_target);
		if (S_ISDIR(link_target.st_mode)) {
			handle_dir(data, path);
			return ;
		}
	}
	if (S_ISDIR(stats.st_mode)) {
		handle_dir(data, path);
	}

}

int main(int ac, char **av) {
	t_main data = {.paths = NULL, .path_count = 0, .modes = {0}, .exit_status=0,.printed=false};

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

	//todo: inefficient:
	// the lstat result should be cached and not retrieved in each of the 3 filter calls
	int i =0;
	while (i < data.path_count) {
		filter_non_existing(&data, data.paths[i]);
		i++;
	}

	i =0;
	while (i < data.path_count) {
		filter_non_dirs(&data, data.paths[i]);
		i++;
	}

	i =0;
	while (i < data.path_count) {
		filter_dirs(&data, data.paths[i]);
		i++;
	}
	cleanup_and_exit(&data, NULL, data.exit_status);
}

