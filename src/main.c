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
 * [ ] Malloc checks for dyn_arr ops
 * [ ] LONG
 * [ ] multiple flags in 1 args
 * [ ] Generell error handling ..
 * [ ] sofar tested with terminal ls. piped ls is diffrent output
 * [ ] file args are not printed
 * [~] TIME sorting
 * [x] line splitting for multiple input paths, currently only for -R
*/

char *get_sub_dir_path(const char *path, const char *sub_name) {
	char *sub_dir;
	int path_len = ft_strlen(path);
	if (path[path_len - 1] == '/') {
		sub_dir = ft_strjoin(path, sub_name);
	} else {
		char *tmp = ft_strjoin(path, "/");
		if (!tmp) {
			ft_fprintf(2, "Malloc error\n");
			return NULL;
		}
		sub_dir = ft_strjoin(tmp, sub_name);
		free(tmp);
	}
	if (!sub_dir) {
		ft_fprintf(2, "Malloc error\n");
		return NULL;
	}
	return sub_dir;
}

//todo: long format
//todo: needs to take max size of the files in the dir
void print_info(t_main *data, const char *name, struct stat stats, size_t max_file_size_in_dir) {
	//if (name[0] == '.' && !data->modes.all) {
	//	return ;
	//}
	data->printed = true;
	if (!data->modes.Long) {
		ft_printf("%s\n", name);
		return ;
	}
	//char *file_path = get_sub_dir_path(path, name); // todo: this was allready allocted and freed before, could be only alloced before
	//if (!file_path) {
	//	//todo: error etc..
	//	return ;
	//}

	char *permissons = "---------";
	char *owner = "OWNER";
	char *flags = "FLAGS";
	char *group = "GROUP";

	//todo: missing link stuff
	ft_printf("%s %u %s %s %u", permissons, stats.st_nlink, owner, group, stats.st_size);
	//stats.st_atim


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
	ft_printf("\n");
	//free(file_path);
}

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

struct dir_content {
	struct my_dir_ent* sub_files;
	int sub_file_count;
	int max_file_size_in_dir;
};

void handle_dir(t_main *data, const char *path);

void rad_dir() {
}

void output_dir(t_main *data, struct dir_content content, char *path) {
	if (!content.sub_file_count) {
		return ;
	}
	data->printed = true;
	apply_sort(data, content.sub_files, content.sub_file_count);

	int recursisive_dir_count = 0;

	for (int i = 0; i < content.sub_file_count; i++) {
		struct my_dir_ent *item = content.sub_files + i;
		if (item->dirent.d_name[0] == '.' && !data->modes.all) {
			continue ;
		}
		print_info(data, item->dirent.d_name, item->stats, content.max_file_size_in_dir);
		bool dir_should_be_added_recursivly = data->modes.recursive
			&& item->dirent.d_type == DT_DIR
			&& ft_strcmp(item->dirent.d_name, ".")
			&& ft_strcmp(item->dirent.d_name, "..");
		if (dir_should_be_added_recursivly) {
			//char *rec_dir = get_sub_dir_path(path, item->dirent.d_name);
			//if (!rec_dir) {
			//	dyn_arr_free((void**)(&content.sub_files));
			//	cleanup_and_exit(data, strerror(errno), errno);
			//}
			if (i != recursisive_dir_count) {
				dyn_arr_add_save((void**)&content.sub_files, item,recursisive_dir_count++);
			} else {
				recursisive_dir_count++;
			}
			//if (dyn_arr_add_save((void**)&data->paths, (void*)(&rec_dir), data->path_count++)) {
			//	free(rec_dir);
			//	dyn_arr_free((void**)(&content.sub_files));
			//	cleanup_and_exit(data, strerror(errno), errno);
			//}
		}
	}

	for (int i = 0; i < recursisive_dir_count; i++) {
		struct my_dir_ent *item = content.sub_files + i;
		char *rec_dir = get_sub_dir_path(path, item->dirent.d_name);
		handle_dir(data, rec_dir);
		free(rec_dir);
	}

	dyn_arr_free((void**)(&content.sub_files));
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
	for (struct dirent *content = readdir(dir); content != NULL; content = readdir(dir)) {

		/*Even though struct dirent is of a certain sice, it is not guaranteed
		 * that the full struct is allocated. For short file names the allocation
		 * might be smaller, which leads to segaults in dyn_arr_add_save. */
		struct my_dir_ent local;
		ft_memcpy(&local.dirent, content, content->d_reclen);
		if (data->modes.Long || data->modes.time) {
			char *sub_file_path = get_sub_dir_path(path, local.dirent.d_name);
			if (!sub_file_path) {
				//todo: error etc..
				return;
			}
			assert(lstat(sub_file_path, &local.stats) == 0);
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
	output_dir(data, content, path);

}

void filter_non_dirs(t_main *data, const char *path) {
	struct stat stat;
	if (lstat(path, &stat) < 0) {
		// todo: error
		ft_fprintf(2, "Error with path: %s: %s\n", path, strerror(errno));
		return ;
	}
	unsigned type_bits = stat.st_mode & S_IFMT;

	if (type_bits == S_IFDIR) { //directory
		return;
	} else {
		size_t max_file_size_in_dir = 0; //todo: needs to be filles for -l
		print_info(data, path, stat, max_file_size_in_dir);
	}
}

void filter_dirs(t_main *data, const char *path) {
	struct stat stat;
	if (lstat(path, &stat) < 0) {
		// todo: error
		ft_fprintf(2, "Error with path: %s: %s\n", path, strerror(errno));
		return ;
	}
	unsigned type_bits = stat.st_mode & S_IFMT;

	if (type_bits == S_IFDIR) { //directory
		handle_dir(data, path);
	}

}

int main(int ac, char **av) {
	t_main data = {.paths = NULL, .path_count = 0, .modes = {0}};

	int init_ret = init(ac, av, &data);
	if (init_ret) {
		return init_ret;
	}

	// todo: need proper sorting
	if (!data.modes.reverse) {
		ft_sort(data.paths + 0, sizeof(char *), data.path_count, cmp_paths);
	} else {
		ft_sort(data.paths + 0, sizeof(char *), data.path_count, cmp_paths_reverse);
	}

	//todo: first needs to handle files that are given as an argument, then dirs..
	//would make sense to push them into 2 diffrent lists.
	int i =0;
	while (i < data.path_count) {
		filter_non_dirs(&data, data.paths[i]);
		i++;
	}

	i =0;
	while (i < data.path_count) {
		// todo: super slow to sort all the time, better lists with sorted insert
		// todo: needs time flag sorting
		if (!data.modes.reverse) {
			ft_sort(data.paths + i, sizeof(char *), data.path_count - i, cmp_paths);
		} else {
			ft_sort(data.paths + i, sizeof(char *), data.path_count - i, cmp_paths_reverse);
		}
		filter_dirs(&data, data.paths[i]);
		i++;
	}
	cleanup_and_exit(&data, NULL, data.exit_status);
}

