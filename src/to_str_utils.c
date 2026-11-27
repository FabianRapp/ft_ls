#include "ft_ls.h"

const char *to_str_args_type(t_args_type type) {
	switch (type) {
		default:
			case (LONG): return "LONG";
			case (RECURSIVE): return "RECURSIVE";
			case (ALL): return "ALL";
			case (REVERSE): return "REVERSE";
			case (PATH): return "PATH";
	}
}
