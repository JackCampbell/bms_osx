/* CFBundleExecutable for Black Mesa.app.
 * Restarts on exit 42 like retail bms.sh. Sets no DYLD_* variables. */
#include <errno.h>
#include <libgen.h>
#include <limits.h>
#include <mach-o/dyld.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

static int is_dir(const char *path)
{
	struct stat st;
	return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static int is_file(const char *path)
{
	struct stat st;
	return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static int has_gameinfo(const char *root)
{
	char path[PATH_MAX];
	snprintf(path, sizeof(path), "%s/bms/gameinfo.txt", root);
	return is_file(path);
}

static void dirname_of(const char *path, char *out, size_t cap)
{
	char tmp[PATH_MAX];
	snprintf(tmp, sizeof(tmp), "%s", path);
	snprintf(out, cap, "%s", dirname(tmp));
}

static int resolve_self(char *macos, size_t cap)
{
	char exe[PATH_MAX], resolved[PATH_MAX];
	uint32_t size = sizeof(exe);
	if (_NSGetExecutablePath(exe, &size) != 0)
		return -1;
	if (!realpath(exe, resolved))
		return -1;
	dirname_of(resolved, macos, cap);
	return 0;
}

static int read_content_path_file(const char *macos, char *out, size_t cap)
{
	char path[PATH_MAX], line[PATH_MAX];
	snprintf(path, sizeof(path), "%s/../Resources/content-path", macos);
	FILE *fp = fopen(path, "r");
	if (!fp)
		return 0;
	if (!fgets(line, sizeof(line), fp))
	{
		fclose(fp);
		return 0;
	}
	fclose(fp);
	size_t n = strlen(line);
	while (n && (line[n - 1] == '\n' || line[n - 1] == '\r'))
		line[--n] = 0;
	if (!n)
		return 0;
	if (line[0] == '/')
		snprintf(out, cap, "%s", line);
	else
		snprintf(out, cap, "%s/../Resources/%s", macos, line);
	char resolved[PATH_MAX];
	if (realpath(out, resolved))
		snprintf(out, cap, "%s", resolved);
	return has_gameinfo(out);
}

static int find_content(const char *macos, int argc, char **argv, char *out, size_t cap)
{
	for (int i = 1; i < argc - 1; i++)
	{
		if (strcmp(argv[i], "-contentdir") == 0)
		{
			if (realpath(argv[i + 1], out))
				return has_gameinfo(out);
			snprintf(out, cap, "%s", argv[i + 1]);
			return has_gameinfo(out);
		}
	}
	const char *env = getenv("BMS_CONTENT");
	if (env && env[0])
	{
		if (realpath(env, out))
			return has_gameinfo(out);
		snprintf(out, cap, "%s", env);
		return has_gameinfo(out);
	}
	if (read_content_path_file(macos, out, cap))
		return 1;
	char app[PATH_MAX], parent[PATH_MAX];
	snprintf(app, sizeof(app), "%s/../..", macos);
	if (realpath(app, parent) && has_gameinfo(parent))
	{
		snprintf(out, cap, "%s", parent);
		return 1;
	}
	return 0;
}

static int argv_has(int argc, char **argv, const char *flag)
{
	for (int i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], flag) == 0)
			return 1;
	}
	return 0;
}

static void set_default_env(const char *macos)
{
	char fonts[PATH_MAX];
	snprintf(fonts, sizeof(fonts), "%s/../Resources/fonts.conf", macos);
	char resolved[PATH_MAX];
	if (is_file(fonts) && realpath(fonts, resolved) && !getenv("FONTCONFIG_FILE"))
		setenv("FONTCONFIG_FILE", resolved, 0);
	if (!getenv("SSL_CERT_FILE") && is_file("/etc/ssl/cert.pem"))
		setenv("SSL_CERT_FILE", "/etc/ssl/cert.pem", 0);
	if (!getenv("SteamAppId"))
		setenv("SteamAppId", "362890", 0);
	if (!getenv("SteamGameId"))
		setenv("SteamGameId", getenv("SteamAppId"), 0);
}

int main(int argc, char **argv)
{
	char macos[PATH_MAX], content[PATH_MAX], game[PATH_MAX], bms[PATH_MAX];
	if (resolve_self(macos, sizeof(macos)) != 0)
	{
		fprintf(stderr, "Black Mesa: cannot resolve this executable\n");
		return 1;
	}
	if (chdir(macos) != 0)
	{
		fprintf(stderr, "Black Mesa: chdir %s: %s\n", macos, strerror(errno));
		return 1;
	}
	if (!find_content(macos, argc, argv, content, sizeof(content)))
	{
		fprintf(stderr,
			"Black Mesa: put this app next to the Steam game folder "
			"(the directory that contains bms/gameinfo.txt), set BMS_CONTENT, "
			"or pass -contentdir.\n");
		return 1;
	}
	snprintf(game, sizeof(game), "%s/bms", content);
	snprintf(bms, sizeof(bms), "%s/bms_osx", macos);
	if (!is_file(bms))
	{
		fprintf(stderr, "Black Mesa: missing %s\n", bms);
		return 1;
	}

	struct rlimit lim;
	if (getrlimit(RLIMIT_NOFILE, &lim) == 0)
	{
		if (lim.rlim_cur < 2048)
			lim.rlim_cur = 2048;
		if (lim.rlim_max < lim.rlim_cur)
			lim.rlim_max = lim.rlim_cur;
		setrlimit(RLIMIT_NOFILE, &lim);
	}
	set_default_env(macos);
	char pathmatch[PATH_MAX];
	snprintf(pathmatch, sizeof(pathmatch), "%s/pathmatch.inf", content);
	if (is_file(pathmatch))
		setenv("ENABLE_PATHMATCH", "1", 0);

	int add_content = !argv_has(argc, argv, "-contentdir");
	int add_game = !argv_has(argc, argv, "-game");
	int extra = add_content * 2 + add_game * 2;
	char **child = calloc((size_t)argc + (size_t)extra + 1, sizeof(*child));
	if (!child)
		return 1;
	int n = 0;
	child[n++] = bms;
	if (add_content)
	{
		child[n++] = "-contentdir";
		child[n++] = content;
	}
	if (add_game)
	{
		child[n++] = "-game";
		child[n++] = game;
	}
	for (int i = 1; i < argc; i++)
		child[n++] = argv[i];
	child[n] = NULL;

	int status = 42;
	while (status == 42)
	{
		pid_t pid = 0;
		int rc = posix_spawn(&pid, bms, NULL, NULL, child, environ);
		if (rc != 0)
		{
			fprintf(stderr, "Black Mesa: launch %s: %s\n", bms, strerror(rc));
			free(child);
			return 1;
		}
		int wstatus = 0;
		if (waitpid(pid, &wstatus, 0) < 0)
		{
			fprintf(stderr, "Black Mesa: waitpid: %s\n", strerror(errno));
			free(child);
			return 1;
		}
		if (WIFEXITED(wstatus))
			status = WEXITSTATUS(wstatus);
		else if (WIFSIGNALED(wstatus))
		{
			free(child);
			return 128 + WTERMSIG(wstatus);
		}
		else
			status = 1;
	}
	free(child);
	return status;
}
