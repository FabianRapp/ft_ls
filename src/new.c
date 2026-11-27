#include "ft_ls.h"

struct my_dir_item {
	struct dirent dirent;
	struct stat stats;
};

struct my_dir {
	struct my_dir_item *items;
};

struct my_dir parse_dir(t_main *data) {
}

void output_dir_content(t_main *data, struct my_dir dir) {
	data->printed = true;
}

void handle_dir(t_main *data, struct my_dir_item *this) {
	if (data->printed) {
		ft_printf("\n");
	}
	ft_printf("%s:\n", this->dirent.d_name);

	parse_dir(data);

	// for main:
	// 1. output files given as args via output_dir_content
	// 2. if there is no recuriveness and there is exactly one dir and no files:
	// ->output_dir_content of the given dir
	output_dir_content(data);
}

