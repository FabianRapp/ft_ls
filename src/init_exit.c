#include "ft_ls.h"
//{"-l", "-l"},
//		{"-R", "--recursive"},
//		{"-a", "--all"},
//		{"-r", "--reverse"},
//		{"-t", "-t"},

static t_modes hanle_double_dash_arg(t_main *data, const char *arg) {

	const char *word_flags[4] = {
		//"--",
		"--l",
		"--recursive",
		"--all",
		"--reverse"
	};
	const t_modes word_bit_patttern[4] = {
		//{,
		//	.Long=0,
		//	.recursive=0,
		//	.all=0,
		//	.reverse=0,
		//	.time=0,
		//},
		{
			.Long=1,
			.recursive=0,
			.all=0,
			.reverse=0,
			.time=0,
		},
		{
			.Long=0,
			.recursive=1,
			.all=0,
			.reverse=0,
			.time=0,
		},
		{
			.Long=0,
			.recursive=0,
			.all=1,
			.reverse=0,
			.time=0,
		},
		{
			.Long=0,
			.recursive=0,
			.all=0,
			.reverse=1,
			.time=0,
		},
	};
	for (size_t i = 0; i < sizeof word_flags / sizeof word_flags[0]; i++) {
		if (!ft_strcmp(arg, word_flags[i])) {
			return word_bit_patttern[i];
		}
	}
	ft_fprintf(2, "error: unexpected argument '%s' found\nUsage: ls [OPTION]... [FILE]...\n", arg);
	cleanup_and_exit(data, NULL, 2);
}


static t_modes args_type(t_main *data, const char *arg) {
	if (arg[0] != '-' || ft_strlen(arg) < 2) {
		return (t_modes){.bits=0b0};
	}
	
	if (arg[1] == '-') {
		return hanle_double_dash_arg(data, arg);
	}

	t_modes modes = {.bits=0};
	for (int char_idx = 1; arg[char_idx]; char_idx++) {
		char c = arg[char_idx];
		if (c == 'l') {
			modes.Long = 1;
		} else if (c == 'R') {
			modes.recursive = 1;
		} else if (c == 'a') {
			modes.all = 1;
		} else if (c == 'r') {
			modes.reverse = 1;
		} else if (c == 't') {
			modes.time = 1;
		} else {
			ft_fprintf(2, "error: unexpected argument '-%c' found\nUsage: ls [OPTION]... [FILE]...\n", c);
			cleanup_and_exit(data, NULL, 2);
		}
	}
	return modes;
}

int init(int ac, char **av, t_main *data) {
	data->printed = false;
	data->exit_status = 0;
	data->paths = dyn_arr_init(sizeof(char *), 0);
	if (!data->paths) {
		cleanup_and_exit(data, strerror(errno), errno);
	}
	data->path_count = 0;

	bool can_be_flag = true;

	for (int i = 1; i < ac; i++) {

		if (can_be_flag && !ft_strcmp("--", av[i])) {
			can_be_flag = false;
			continue ;
		}
	
		t_modes new_modes = {0};
		if (can_be_flag) {
			new_modes = args_type(data, av[i]);
			data->modes.bits |= new_modes.bits;
		}
	
		if (new_modes.bits == 0) { // current arg is a path
			// todo: we need to look at every path
			// if path is dir then append to paths
			// else if path exists but is not dir needs to be handled first, but not here. first wrong args need to be fully found
			// else if not found give error and continue after setting an exit status of 2
			char *path = ft_strdup(av[i]);
			if (!path || dyn_arr_add_save((void**)(&data->paths), (void*)(&path), data->path_count)) {
				free(path);
				cleanup_and_exit(data, strerror(errno), errno);
			}
			data->path_count++;
		}
	}

	//ft_printf("path count: %d\n", path_count);
	
	if (data->path_count == 0) {
		char *cur_dir = ft_strdup(".");
		if (!cur_dir || dyn_arr_add_save((void**)(&data->paths), (void*)(&cur_dir), data->path_count)) {
			free(cur_dir);
			cleanup_and_exit(data, strerror(errno), errno);
		}
		data->path_count = 1;
	}
	return 0;
}

__attribute__((noreturn)) void cleanup_and_exit(t_main *data, char *reason, int status) {
	for (int i = 0; i < data->path_count; i++) {
		free(data->paths[i]);
	}
	dyn_arr_free((void **)(&data->paths));

	if (reason) {
		ft_fprintf(2, "ft_ls: Error: %s\n", reason);
	}
	exit(status);
}
