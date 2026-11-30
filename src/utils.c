#include <libft.h>

char *get_sub_path(const char *path, const char *sub_name) {
	char *sub;
	int path_len = ft_strlen(path);
	if (path[path_len - 1] == '/') {
		sub = ft_strjoin(path, sub_name);
	} else {
		char *tmp = ft_strjoin(path, "/");
		if (!tmp) {
			return NULL;
		}
		sub = ft_strjoin(tmp, sub_name);
		free(tmp);
	}
	if (!sub) {
		return NULL;
	}
	return sub;
}
