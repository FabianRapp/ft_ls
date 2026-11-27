#include <libft.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdarg.h>


const char ft_ls[] = "./ft_ls";
const char ls[] = "/usr/bin/ls";


static char *pipe_to_str(int fd) {
	char *return_str = ft_strdup("");
	char buf[1024];
	int read_ret;
	do  {
		read_ret = read(fd, buf, sizeof buf - 1);
		buf[read_ret] = 0;
		if(!ft_strjoin_inplace(&return_str, buf)) {
			ft_fprintf(2, "ERROR: could not malloc: %s\n", strerror(errno));
			return NULL;
		}
	} while (read_ret != 0);
	return return_str;
}

// returns the stdout+std error output as a string with stdout.append(stderr)
char *run_and_capture(const char *exe, char **argv) {
	int out[2];
	int err[2];

	pipe(out);
	pipe(err);

	pid_t pid = fork();

	if (pid == 0) {
		dup2(out[1], 1);
		dup2(err[1], 2);
		close(out[0]);
		close(err[0]);
		execv(exe, argv);
		exit(1);
	} else if (pid < 0) {
		ft_fprintf(2, "ERROR: could not fork: %s\n", strerror(errno));
		close(out[0]);
		close(err[0]);
		close(out[1]);
		close(err[1]);
		return NULL;
	}
	// parent process
	close(out[1]);
	close(err[1]);

	int status = 0;
	int wait_ret = waitpid(pid, &status, 0);
	if (wait_ret < 0) {
		ft_fprintf(2, "ERROR: could not waitpid: %s\n", strerror(errno));
		return NULL;
	} else if (wait_ret == 0) {
		ft_fprintf(2, "waitpid ret 0\n");
		return NULL;
	} else if (wait_ret != pid) {
		ft_fprintf(2, "ERROR: could not waitpid: pid: %d, waitpid ret: %d\n", pid, wait_ret);
		return NULL;
	} else {
		//ft_fprintf(2, "Sueccess waitpid\n");
	}

	// read pipe outputs
	char *out_str = pipe_to_str(out[0]);
	close(out[0]);
	char *out_err = pipe_to_str(err[0]);
	close(err[0]);

	char *result = ft_strjoin(out_str, out_err);
	free(out_str);
	free(out_err);
	return result;
}

void make_argv(char **argv, char *first_arg, ...) {
	va_list list;
	va_start(list, first_arg);

	argv[0] = ft_strdup(first_arg);
	int i = 1;
	while ((argv[i - 1] && i < 1023)) {
		argv[i] = va_arg(list, char *);
		if (argv[i]) {
			argv[i] = ft_strdup(argv[i]);
			// todo: malloc error
		}
		i++;
	}
	argv[1023] = NULL;
}


int run_test(char *target_dir, char *flags1, char *flags2) {
	char *argv[1024];

	make_argv(argv, "ls", target_dir, flags1, flags2, NULL);
	char *base = run_and_capture(ls, argv);

	free(argv[0]);

	argv[0] = ft_strdup("ft_ls");
	char *mine = run_and_capture(ft_ls, argv);

	for (int i = 0; argv[i]; i++) {
		ft_fprintf(1, "argv[%d]: %s\n", i, argv[i]);
		free(argv[i]);
	}

	ft_fprintf(1, "Base:\n|%s|Mine:\n|%s|\n", base, mine);

	free(mine);
	free(base);
	return 0;
}


int main(void) {
	setenv("LC_ALL", "C", 1);

	ft_printf("Starting tests..\n");

	//run_test("test", "-r");
	run_test("test", "-z", "");
}
