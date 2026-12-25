#define _GNU_SOURCE

#include "linuxtools.h"

#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#if defined(__GLIBC__)
#include <execinfo.h>
#define LT_HAS_BACKTRACE 1
#else
#define LT_HAS_BACKTRACE 0
#endif

#define LT_SMALL 256
#define LT_LARGE 4096

static char os_name[LT_SMALL];
static char os_id[LT_SMALL];
static char os_version[LT_SMALL];
static int os_loaded = 0;
static char kernel[LT_SMALL];
static char arch[LT_SMALL];
static char hostname_buffer[LT_SMALL];
static char username[LT_SMALL];
static char cpu_model[LT_SMALL];
static char session_type[LT_SMALL];
static char desktop[LT_SMALL];
static char sandbox[LT_SMALL];
static char xdg_buffer[LT_LARGE];
static char user_dir_buffer[LT_LARGE];
static char executable[LT_LARGE];
static char crash_text[16384];

static int instance_fd = -1;
static char instance_path[LT_LARGE];
static pid_t inhibit_pid = -1;
static int crash_fd = -1;

static void copy_text(char *target, size_t size, const char *value)
{
	if (size == 0) return;
	if (value == NULL) value = "";
	strncpy(target, value, size - 1);
	target[size - 1] = '\0';
}

static void trim(char *text)
{
	size_t length = strlen(text);
	while (length > 0 && (text[length - 1] == '\n' || text[length - 1] == '\r' || text[length - 1] == ' ' || text[length - 1] == '\t'))
		text[--length] = '\0';
	size_t start = 0;
	while (text[start] == ' ' || text[start] == '\t')
		start++;
	if (start > 0) memmove(text, text + start, length - start + 1);
}

static void unquote(char *text)
{
	size_t length = strlen(text);
	if (length >= 2 && (text[0] == '"' || text[0] == '\'') && text[length - 1] == text[0])
	{
		memmove(text, text + 1, length - 2);
		text[length - 2] = '\0';
	}
}

static int read_file(const char *path, char *buffer, size_t size)
{
	FILE *file = fopen(path, "r");
	if (file == NULL) return 0;
	size_t count = fread(buffer, 1, size - 1, file);
	buffer[count] = '\0';
	fclose(file);
	return 1;
}

static long read_number(const char *path, long fallback)
{
	char buffer[64];
	if (!read_file(path, buffer, sizeof(buffer))) return fallback;
	char *end = NULL;
	long value = strtol(buffer, &end, 10);
	return end == buffer ? fallback : value;
}

static void load_os(void)
{
	if (os_loaded) return;
	os_loaded = 1;
	copy_text(os_name, sizeof(os_name), "Linux");
	copy_text(os_id, sizeof(os_id), "linux");
	os_version[0] = '\0';
	FILE *file = fopen("/etc/os-release", "r");
	if (file == NULL) file = fopen("/usr/lib/os-release", "r");
	if (file == NULL) return;
	char line[LT_SMALL * 2];
	while (fgets(line, sizeof(line), file) != NULL)
	{
		char *equals = strchr(line, '=');
		if (equals == NULL) continue;
		*equals = '\0';
		char *value = equals + 1;
		trim(value);
		unquote(value);
		if (strcmp(line, "PRETTY_NAME") == 0) copy_text(os_name, sizeof(os_name), value);
		else if (strcmp(line, "ID") == 0) copy_text(os_id, sizeof(os_id), value);
		else if (strcmp(line, "VERSION_ID") == 0) copy_text(os_version, sizeof(os_version), value);
	}
	fclose(file);
}

const char *lt_os_name(void)
{
	load_os();
	return os_name;
}

const char *lt_os_id(void)
{
	load_os();
	return os_id;
}

const char *lt_os_version(void)
{
	load_os();
	return os_version;
}

const char *lt_kernel(void)
{
	struct utsname info;
	if (uname(&info) == 0) copy_text(kernel, sizeof(kernel), info.release);
	else
		kernel[0] = '\0';
	return kernel;
}

const char *lt_arch(void)
{
	struct utsname info;
	if (uname(&info) == 0) copy_text(arch, sizeof(arch), info.machine);
	else
		arch[0] = '\0';
	return arch;
}

const char *lt_hostname(void)
{
	if (gethostname(hostname_buffer, sizeof(hostname_buffer)) != 0) hostname_buffer[0] = '\0';
	hostname_buffer[sizeof(hostname_buffer) - 1] = '\0';
	return hostname_buffer;
}

const char *lt_username(void)
{
	struct passwd *entry = getpwuid(getuid());
	if (entry != NULL && entry->pw_name != NULL) copy_text(username, sizeof(username), entry->pw_name);
	else
		copy_text(username, sizeof(username), getenv("USER"));
	return username;
}

const char *lt_cpu_model(void)
{
	cpu_model[0] = '\0';
	FILE *file = fopen("/proc/cpuinfo", "r");
	if (file == NULL) return cpu_model;
	char line[LT_SMALL * 2];
	while (fgets(line, sizeof(line), file) != NULL)
	{
		if (strncmp(line, "model name", 10) == 0 || strncmp(line, "Hardware", 8) == 0 || strncmp(line, "Model", 5) == 0)
		{
			char *colon = strchr(line, ':');
			if (colon == NULL) continue;
			char *value = colon + 1;
			trim(value);
			copy_text(cpu_model, sizeof(cpu_model), value);
			if (strncmp(line, "model name", 10) == 0) break;
		}
	}
	fclose(file);
	return cpu_model;
}

int lt_cpu_cores(void)
{
	long count = sysconf(_SC_NPROCESSORS_ONLN);
	return count > 0 ? (int)count : 1;
}

static double meminfo(const char *key)
{
	FILE *file = fopen("/proc/meminfo", "r");
	if (file == NULL) return -1;
	char line[LT_SMALL];
	size_t length = strlen(key);
	double result = -1;
	while (fgets(line, sizeof(line), file) != NULL)
	{
		if (strncmp(line, key, length) == 0 && line[length] == ':')
		{
			result = strtod(line + length + 1, NULL) / 1024.0;
			break;
		}
	}
	fclose(file);
	return result;
}

double lt_memory_total(void)
{
	return meminfo("MemTotal");
}

double lt_memory_available(void)
{
	double value = meminfo("MemAvailable");
	return value >= 0 ? value : meminfo("MemFree");
}

static double status_value(const char *key)
{
	FILE *file = fopen("/proc/self/status", "r");
	if (file == NULL) return -1;
	char line[LT_SMALL];
	size_t length = strlen(key);
	double result = -1;
	while (fgets(line, sizeof(line), file) != NULL)
	{
		if (strncmp(line, key, length) == 0 && line[length] == ':')
		{
			result = strtod(line + length + 1, NULL) / 1024.0;
			break;
		}
	}
	fclose(file);
	return result;
}

double lt_process_memory(void)
{
	return status_value("VmRSS");
}

double lt_process_peak_memory(void)
{
	return status_value("VmHWM");
}

double lt_uptime(void)
{
	struct sysinfo info;
	return sysinfo(&info) == 0 ? (double)info.uptime : -1;
}

double lt_load_average(void)
{
	double values[3];
	return getloadavg(values, 1) == 1 ? values[0] : -1;
}

const char *lt_session_type(void)
{
	const char *value = getenv("XDG_SESSION_TYPE");
	if (value == NULL || value[0] == '\0')
	{
		if (getenv("WAYLAND_DISPLAY") != NULL) value = "wayland";
		else if (getenv("DISPLAY") != NULL) value = "x11";
		else
			value = "tty";
	}
	copy_text(session_type, sizeof(session_type), value);
	return session_type;
}

const char *lt_desktop(void)
{
	const char *value = getenv("XDG_CURRENT_DESKTOP");
	if (value == NULL || value[0] == '\0') value = getenv("DESKTOP_SESSION");
	copy_text(desktop, sizeof(desktop), value);
	return desktop;
}

int lt_is_steam_deck(void)
{
	const char *flag = getenv("SteamDeck");
	if (flag != NULL && strcmp(flag, "1") == 0) return 1;
	char buffer[LT_SMALL];
	if (read_file("/sys/devices/virtual/dmi/id/board_vendor", buffer, sizeof(buffer)))
	{
		trim(buffer);
		if (strcmp(buffer, "Valve") == 0) return 1;
	}
	return 0;
}

int lt_is_gamescope(void)
{
	const char *wrapper = getenv("GAMESCOPE_WAYLAND_DISPLAY");
	if (wrapper != NULL && wrapper[0] != '\0') return 1;
	const char *desktopName = getenv("XDG_CURRENT_DESKTOP");
	return desktopName != NULL && strstr(desktopName, "gamescope") != NULL;
}

const char *lt_sandbox(void)
{
	if (access("/.flatpak-info", F_OK) == 0) copy_text(sandbox, sizeof(sandbox), "flatpak");
	else if (getenv("SNAP") != NULL) copy_text(sandbox, sizeof(sandbox), "snap");
	else if (getenv("APPIMAGE") != NULL) copy_text(sandbox, sizeof(sandbox), "appimage");
	else if (getenv("STEAM_RUNTIME") != NULL || getenv("PRESSURE_VESSEL_RUNTIME") != NULL) copy_text(sandbox, sizeof(sandbox), "steam");
	else
		copy_text(sandbox, sizeof(sandbox), "none");
	return sandbox;
}

static int capture(const char *command, char *buffer, size_t size)
{
	FILE *pipe = popen(command, "r");
	if (pipe == NULL) return 0;
	size_t count = fread(buffer, 1, size - 1, pipe);
	buffer[count] = '\0';
	int status = pclose(pipe);
	return status == 0;
}

int lt_dark_mode(void)
{
	const char *theme = getenv("GTK_THEME");
	if (theme != NULL && strcasestr(theme, "dark") != NULL) return 1;
	char buffer[LT_SMALL];
	if (lt_command_exists("gsettings"))
	{
		if (capture("gsettings get org.gnome.desktop.interface color-scheme 2>/dev/null", buffer, sizeof(buffer)))
		{
			if (strstr(buffer, "dark") != NULL) return 1;
			if (strstr(buffer, "light") != NULL || strstr(buffer, "default") != NULL) return 0;
		}
		if (capture("gsettings get org.gnome.desktop.interface gtk-theme 2>/dev/null", buffer, sizeof(buffer)))
			return strcasestr(buffer, "dark") != NULL ? 1 : 0;
	}
	return -1;
}

static int each_supply(const char *type, char *found, size_t size)
{
	DIR *dir = opendir("/sys/class/power_supply");
	if (dir == NULL) return 0;
	struct dirent *entry;
	int result = 0;
	while ((entry = readdir(dir)) != NULL)
	{
		if (entry->d_name[0] == '.') continue;
		char path[LT_LARGE];
		char buffer[LT_SMALL];
		snprintf(path, sizeof(path), "/sys/class/power_supply/%s/type", entry->d_name);
		if (!read_file(path, buffer, sizeof(buffer))) continue;
		trim(buffer);
		if (strcmp(buffer, type) != 0) continue;
		if (strcmp(type, "Battery") == 0)
		{
			snprintf(path, sizeof(path), "/sys/class/power_supply/%s/scope", entry->d_name);
			if (read_file(path, buffer, sizeof(buffer)))
			{
				trim(buffer);
				if (strcmp(buffer, "Device") == 0) continue;
			}
		}
		snprintf(found, size, "/sys/class/power_supply/%s", entry->d_name);
		result = 1;
		break;
	}
	closedir(dir);
	return result;
}

int lt_battery_level(void)
{
	char base[LT_LARGE];
	if (!each_supply("Battery", base, sizeof(base))) return -1;
	char path[LT_LARGE + 32];
	snprintf(path, sizeof(path), "%s/capacity", base);
	long value = read_number(path, -1);
	if (value >= 0) return value > 100 ? 100 : (int)value;
	snprintf(path, sizeof(path), "%s/energy_now", base);
	long now = read_number(path, -1);
	snprintf(path, sizeof(path), "%s/energy_full", base);
	long full = read_number(path, -1);
	if (now >= 0 && full > 0) return (int)(now * 100 / full);
	return -1;
}

int lt_battery_state(void)
{
	char base[LT_LARGE];
	if (!each_supply("Battery", base, sizeof(base))) return -1;
	char path[LT_LARGE + 32];
	char buffer[LT_SMALL];
	snprintf(path, sizeof(path), "%s/status", base);
	if (!read_file(path, buffer, sizeof(buffer))) return 0;
	trim(buffer);
	if (strcmp(buffer, "Charging") == 0) return 1;
	if (strcmp(buffer, "Discharging") == 0) return 2;
	if (strcmp(buffer, "Full") == 0) return 3;
	if (strcmp(buffer, "Not charging") == 0) return 4;
	return 0;
}

int lt_on_ac(void)
{
	char base[LT_LARGE];
	if (!each_supply("Mains", base, sizeof(base))) return lt_battery_level() < 0 ? 1 : -1;
	char path[LT_LARGE + 32];
	snprintf(path, sizeof(path), "%s/online", base);
	long value = read_number(path, -1);
	return value < 0 ? -1 : (value > 0 ? 1 : 0);
}

double lt_cpu_temperature(void)
{
	double best = -1000;
	char path[LT_LARGE];
	char buffer[LT_SMALL];
	for (int i = 0; i < 64; i++)
	{
		snprintf(path, sizeof(path), "/sys/class/thermal/thermal_zone%d/temp", i);
		long value = read_number(path, LONG_MIN);
		if (value == LONG_MIN)
		{
			if (i > 0 && access(path, F_OK) != 0) break;
			continue;
		}
		snprintf(path, sizeof(path), "/sys/class/thermal/thermal_zone%d/type", i);
		int cpu = 1;
		if (read_file(path, buffer, sizeof(buffer)))
		{
			trim(buffer);
			cpu = strcasestr(buffer, "cpu") != NULL || strcasestr(buffer, "pkg") != NULL || strcasestr(buffer, "soc") != NULL
				|| strcasestr(buffer, "k10temp") != NULL || strcasestr(buffer, "acpitz") != NULL;
		}
		double celsius = value > 1000 ? value / 1000.0 : (double)value;
		if (cpu && celsius > best && celsius < 150) best = celsius;
	}
	return best <= -1000 ? -1 : best;
}

static const char *home_dir(void)
{
	const char *home = getenv("HOME");
	if (home != NULL && home[0] != '\0') return home;
	struct passwd *entry = getpwuid(getuid());
	return entry != NULL && entry->pw_dir != NULL ? entry->pw_dir : "/tmp";
}

const char *lt_xdg_dir(int kind)
{
	const char *home = home_dir();
	const char *variable = NULL;
	const char *fallback = NULL;
	switch (kind)
	{
		case 0:
			variable = "XDG_CONFIG_HOME";
			fallback = "/.config";
			break;
		case 1:
			variable = "XDG_DATA_HOME";
			fallback = "/.local/share";
			break;
		case 2:
			variable = "XDG_CACHE_HOME";
			fallback = "/.cache";
			break;
		case 3:
			variable = "XDG_STATE_HOME";
			fallback = "/.local/state";
			break;
		case 4:
		{
			const char *runtime = getenv("XDG_RUNTIME_DIR");
			if (runtime != NULL && runtime[0] == '/') copy_text(xdg_buffer, sizeof(xdg_buffer), runtime);
			else
				snprintf(xdg_buffer, sizeof(xdg_buffer), "/tmp");
			return xdg_buffer;
		}
		default:
			copy_text(xdg_buffer, sizeof(xdg_buffer), home);
			return xdg_buffer;
	}
	const char *value = getenv(variable);
	if (value != NULL && value[0] == '/') copy_text(xdg_buffer, sizeof(xdg_buffer), value);
	else
		snprintf(xdg_buffer, sizeof(xdg_buffer), "%s%s", home, fallback);
	return xdg_buffer;
}

const char *lt_user_dir(const char *name)
{
	const char *home = home_dir();
	user_dir_buffer[0] = '\0';
	if (name == NULL || name[0] == '\0') return user_dir_buffer;
	char key[LT_SMALL];
	snprintf(key, sizeof(key), "XDG_%s_DIR", name);
	char path[LT_LARGE];
	snprintf(path, sizeof(path), "%s/user-dirs.dirs", lt_xdg_dir(0));
	FILE *file = fopen(path, "r");
	if (file != NULL)
	{
		char line[LT_LARGE];
		size_t length = strlen(key);
		while (fgets(line, sizeof(line), file) != NULL)
		{
			if (strncmp(line, key, length) != 0 || line[length] != '=') continue;
			char *value = line + length + 1;
			trim(value);
			unquote(value);
			if (strncmp(value, "$HOME", 5) == 0) snprintf(user_dir_buffer, sizeof(user_dir_buffer), "%s%s", home, value + 5);
			else
				copy_text(user_dir_buffer, sizeof(user_dir_buffer), value);
			break;
		}
		fclose(file);
	}
	if (user_dir_buffer[0] == '\0')
	{
		const char *folder = strcmp(name, "DESKTOP") == 0 ? "Desktop"
			: strcmp(name, "DOCUMENTS") == 0 ? "Documents"
			: strcmp(name, "DOWNLOAD") == 0 ? "Downloads"
			: strcmp(name, "MUSIC") == 0 ? "Music"
			: strcmp(name, "PICTURES") == 0 ? "Pictures"
			: strcmp(name, "VIDEOS") == 0 ? "Videos"
			: strcmp(name, "TEMPLATES") == 0 ? "Templates"
			: strcmp(name, "PUBLICSHARE") == 0 ? "Public" : NULL;
		if (folder != NULL) snprintf(user_dir_buffer, sizeof(user_dir_buffer), "%s/%s", home, folder);
	}
	return user_dir_buffer;
}

const char *lt_executable_path(void)
{
	ssize_t count = readlink("/proc/self/exe", executable, sizeof(executable) - 1);
	executable[count > 0 ? count : 0] = '\0';
	return executable;
}

int lt_command_exists(const char *name)
{
	if (name == NULL || name[0] == '\0') return 0;
	if (strchr(name, '/') != NULL) return access(name, X_OK) == 0;
	const char *path = getenv("PATH");
	if (path == NULL) path = "/usr/local/bin:/usr/bin:/bin";
	char copy[LT_LARGE];
	copy_text(copy, sizeof(copy), path);
	char *save = NULL;
	for (char *part = strtok_r(copy, ":", &save); part != NULL; part = strtok_r(NULL, ":", &save))
	{
		char candidate[LT_LARGE * 2];
		snprintf(candidate, sizeof(candidate), "%s/%s", part, name);
		if (access(candidate, X_OK) == 0) return 1;
	}
	return 0;
}

static pid_t spawn(char *const argv[], int detach)
{
	pid_t child = fork();
	if (child < 0) return -1;
	if (child == 0)
	{
		if (detach)
		{
			setsid();
			pid_t grandchild = fork();
			if (grandchild != 0) _exit(grandchild < 0 ? 1 : 0);
		}
		int null = open("/dev/null", O_RDWR);
		if (null >= 0)
		{
			dup2(null, 0);
			dup2(null, 1);
			dup2(null, 2);
			if (null > 2) close(null);
		}
		execvp(argv[0], argv);
		_exit(127);
	}
	if (detach)
	{
		int status = 0;
		waitpid(child, &status, 0);
		return WIFEXITED(status) && WEXITSTATUS(status) == 0 ? 0 : -1;
	}
	return child;
}

int lt_open(const char *target)
{
	if (target == NULL || target[0] == '\0') return 0;
	const char *tool = lt_command_exists("xdg-open") ? "xdg-open" : (lt_command_exists("gio") ? "gio" : NULL);
	if (tool == NULL) return 0;
	if (strcmp(tool, "gio") == 0)
	{
		char *argv[] = {(char *)"gio", (char *)"open", (char *)target, NULL};
		return spawn(argv, 1) == 0;
	}
	char *argv[] = {(char *)"xdg-open", (char *)target, NULL};
	return spawn(argv, 1) == 0;
}

int lt_notify(const char *title, const char *body, const char *icon, int urgency, int timeout)
{
	if (!lt_command_exists("notify-send")) return 0;
	const char *level = urgency <= 0 ? "low" : (urgency >= 2 ? "critical" : "normal");
	char timeoutText[32];
	snprintf(timeoutText, sizeof(timeoutText), "%d", timeout < 0 ? -1 : timeout);
	char *argv[12];
	int count = 0;
	argv[count++] = (char *)"notify-send";
	argv[count++] = (char *)"-u";
	argv[count++] = (char *)level;
	if (timeout >= 0)
	{
		argv[count++] = (char *)"-t";
		argv[count++] = timeoutText;
	}
	if (icon != NULL && icon[0] != '\0')
	{
		argv[count++] = (char *)"-i";
		argv[count++] = (char *)icon;
	}
	argv[count++] = (char *)(title != NULL ? title : "");
	if (body != NULL && body[0] != '\0') argv[count++] = (char *)body;
	argv[count] = NULL;
	return spawn(argv, 1) == 0;
}

int lt_run(const char *command)
{
	if (command == NULL || command[0] == '\0') return 0;
	char *argv[] = {(char *)"/bin/sh", (char *)"-c", (char *)command, NULL};
	return spawn(argv, 1) == 0;
}

typedef int (*gamemode_call)(pid_t);
typedef int (*gamemode_simple)(void);

static void *gamemode_library = NULL;
static int gamemode_tried = 0;

static void *gamemode(void)
{
	if (!gamemode_tried)
	{
		gamemode_tried = 1;
		gamemode_library = dlopen("libgamemode.so.0", RTLD_NOW);
		if (gamemode_library == NULL) gamemode_library = dlopen("libgamemode.so", RTLD_NOW);
	}
	return gamemode_library;
}

int lt_gamemode_available(void)
{
	return gamemode() != NULL;
}

int lt_gamemode_request(int start)
{
	void *library = gamemode();
	if (library == NULL) return -1;
	gamemode_simple call = (gamemode_simple)dlsym(library, start ? "real_gamemode_request_start" : "real_gamemode_request_end");
	if (call == NULL) return -1;
	return call() == 0 ? 1 : 0;
}

int lt_gamemode_status(void)
{
	void *library = gamemode();
	if (library == NULL) return -1;
	gamemode_simple call = (gamemode_simple)dlsym(library, "real_gamemode_query_status");
	return call == NULL ? -1 : call();
}

int lt_instance_lock(const char *name)
{
	if (instance_fd >= 0) return 1;
	if (name == NULL || name[0] == '\0') name = "game";
	snprintf(instance_path, sizeof(instance_path), "%s/%s.lock", lt_xdg_dir(4), name);
	int fd = open(instance_path, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
	if (fd < 0) return -1;
	if (flock(fd, LOCK_EX | LOCK_NB) != 0)
	{
		close(fd);
		return errno == EWOULDBLOCK ? 0 : -1;
	}
	char pidText[32];
	int length = snprintf(pidText, sizeof(pidText), "%d\n", (int)getpid());
	if (ftruncate(fd, 0) == 0 && write(fd, pidText, (size_t)length) < 0) {}
	instance_fd = fd;
	return 1;
}

void lt_instance_unlock(void)
{
	if (instance_fd < 0) return;
	flock(instance_fd, LOCK_UN);
	close(instance_fd);
	unlink(instance_path);
	instance_fd = -1;
}

int lt_get_priority(void)
{
	errno = 0;
	int value = getpriority(PRIO_PROCESS, 0);
	return errno != 0 ? 0 : value;
}

int lt_set_priority(int value)
{
	if (value < -20) value = -20;
	if (value > 19) value = 19;
	return setpriority(PRIO_PROCESS, 0, value) == 0;
}

int lt_inhibit_sleep(const char *reason)
{
	if (inhibit_pid > 0) return 1;
	if (!lt_command_exists("systemd-inhibit")) return 0;
	char why[LT_SMALL * 2];
	snprintf(why, sizeof(why), "--why=%s", reason != NULL && reason[0] != '\0' ? reason : "Playing");
	const char *self = lt_executable_path();
	const char *slash = strrchr(self, '/');
	char who[LT_SMALL];
	snprintf(who, sizeof(who), "--who=%s", slash != NULL && slash[1] != '\0' ? slash + 1 : "game");
	char *argv[] = {(char *)"systemd-inhibit", (char *)"--what=idle:sleep", who, why, (char *)"--mode=block", (char *)"sleep", (char *)"infinity", NULL};
	pid_t child = spawn(argv, 0);
	if (child <= 0) return 0;
	usleep(50000);
	if (waitpid(child, NULL, WNOHANG) == child) return 0;
	inhibit_pid = child;
	return 1;
}

void lt_release_sleep(void)
{
	if (inhibit_pid <= 0) return;
	kill(inhibit_pid, SIGTERM);
	waitpid(inhibit_pid, NULL, 0);
	inhibit_pid = -1;
}

static void write_text(int fd, const char *text)
{
	size_t length = strlen(text);
	while (length > 0)
	{
		ssize_t written = write(fd, text, length);
		if (written <= 0) return;
		text += written;
		length -= (size_t)written;
	}
}

static void crash_signal(int number)
{
	if (crash_fd >= 0)
	{
		char header[128];
		snprintf(header, sizeof(header), "Signal %d (%s) at %ld\n", number, strsignal(number), (long)time(NULL));
		write_text(crash_fd, header);
#if LT_HAS_BACKTRACE
		void *frames[64];
		int count = backtrace(frames, 64);
		backtrace_symbols_fd(frames, count, crash_fd);
#endif
		fsync(crash_fd);
	}
	signal(number, SIG_DFL);
	raise(number);
}

int lt_crash_handler(const char *path)
{
	if (path == NULL || path[0] == '\0') return 0;
	crash_text[0] = '\0';
	read_file(path, crash_text, sizeof(crash_text));
	if (crash_fd >= 0) close(crash_fd);
	crash_fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
	if (crash_fd < 0) return 0;
#if LT_HAS_BACKTRACE
	void *warm[1];
	backtrace(warm, 1);
#endif
	struct sigaction action;
	memset(&action, 0, sizeof(action));
	action.sa_handler = crash_signal;
	sigemptyset(&action.sa_mask);
	action.sa_flags = SA_RESETHAND;
	int signals[] = {SIGSEGV, SIGABRT, SIGFPE, SIGILL, SIGBUS};
	for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); i++)
		sigaction(signals[i], &action, NULL);
	return 1;
}

const char *lt_last_crash(void)
{
	return crash_text;
}

#ifndef LT_SYS
#define LT_SYS "/sys"
#endif

#ifndef LT_PROC
#define LT_PROC "/proc"
#endif

static char gpu_json[LT_LARGE * 2];
static char input_json[LT_LARGE * 4];
static char network_json[LT_LARGE * 2];

typedef struct
{
	char *data;
	size_t size;
	size_t length;
	int overflow;
} lt_json;

static void json_raw(lt_json *json, const char *text)
{
	size_t add = strlen(text);
	if (json->overflow || json->length + add + 1 >= json->size)
	{
		json->overflow = 1;
		return;
	}
	memcpy(json->data + json->length, text, add);
	json->length += add;
	json->data[json->length] = '\0';
}

static void json_string(lt_json *json, const char *text)
{
	char piece[8];
	json_raw(json, "\"");
	for (const unsigned char *c = (const unsigned char *)(text == NULL ? "" : text); *c != '\0'; c++)
	{
		if (*c == '"' || *c == '\\')
		{
			piece[0] = '\\';
			piece[1] = (char)*c;
			piece[2] = '\0';
		}
		else if (*c < 0x20)
		{
			snprintf(piece, sizeof(piece), "\\u%04x", *c);
		}
		else
		{
			piece[0] = (char)*c;
			piece[1] = '\0';
		}
		json_raw(json, piece);
	}
	json_raw(json, "\"");
}

static void json_field_string(lt_json *json, const char *name, const char *value, int comma)
{
	if (comma) json_raw(json, ",");
	json_string(json, name);
	json_raw(json, ":");
	json_string(json, value);
}

static void json_field_number(lt_json *json, const char *name, double value, int comma)
{
	char number[64];
	if (comma) json_raw(json, ",");
	json_string(json, name);
	json_raw(json, ":");
	snprintf(number, sizeof(number), "%.0f", value);
	json_raw(json, number);
}

static void json_field_bool(lt_json *json, const char *name, int value, int comma)
{
	if (comma) json_raw(json, ",");
	json_string(json, name);
	json_raw(json, value ? ":true" : ":false");
}

static const char *gpu_vendor_name(long id)
{
	switch (id)
	{
		case 0x10de: return "NVIDIA";
		case 0x1002: return "AMD";
		case 0x8086: return "Intel";
		case 0x1af4: return "VirtIO";
		case 0x15ad: return "VMware";
		case 0x80ee: return "VirtualBox";
		case 0x5143: return "Qualcomm";
		case 0x13b5: return "ARM";
		default: return "Unknown";
	}
}

static long read_hex(const char *path, long fallback)
{
	char buffer[64];
	if (!read_file(path, buffer, sizeof(buffer))) return fallback;
	char *end = NULL;
	long value = strtol(buffer, &end, 16);
	return end == buffer ? fallback : value;
}

const char *lt_gpu_list(void)
{
	lt_json json = {gpu_json, sizeof(gpu_json), 0, 0};
	gpu_json[0] = '\0';
	json_raw(&json, "[");
	DIR *dir = opendir(LT_SYS "/class/drm");
	int count = 0;
	if (dir != NULL)
	{
		struct dirent *entry;
		while ((entry = readdir(dir)) != NULL)
		{
			if (strncmp(entry->d_name, "card", 4) != 0 || strchr(entry->d_name, '-') != NULL) continue;
			char path[LT_LARGE];
			snprintf(path, sizeof(path), LT_SYS "/class/drm/%s/device/vendor", entry->d_name);
			long vendor = read_hex(path, -1);
			if (vendor < 0) continue;
			snprintf(path, sizeof(path), LT_SYS "/class/drm/%s/device/device", entry->d_name);
			long device = read_hex(path, 0);
			char driver[LT_SMALL] = "";
			char link[LT_LARGE];
			snprintf(path, sizeof(path), LT_SYS "/class/drm/%s/device/driver", entry->d_name);
			ssize_t length = readlink(path, link, sizeof(link) - 1);
			if (length > 0)
			{
				link[length] = '\0';
				const char *slash = strrchr(link, '/');
				copy_text(driver, sizeof(driver), slash != NULL ? slash + 1 : link);
			}
			snprintf(path, sizeof(path), LT_SYS "/class/drm/%s/device/boot_vga", entry->d_name);
			long boot = read_number(path, 0);
			snprintf(path, sizeof(path), LT_SYS "/class/drm/%s/device/mem_info_vram_total", entry->d_name);
			long vram = read_number(path, 0);
			char ids[32];
			snprintf(ids, sizeof(ids), "%04lx:%04lx", vendor, device);
			if (count++ > 0) json_raw(&json, ",");
			json_raw(&json, "{");
			json_field_string(&json, "card", entry->d_name, 0);
			json_field_string(&json, "vendor", gpu_vendor_name(vendor), 1);
			json_field_string(&json, "id", ids, 1);
			json_field_string(&json, "driver", driver, 1);
			json_field_number(&json, "vram", (double)vram, 1);
			json_field_bool(&json, "primary", boot == 1, 1);
			json_raw(&json, "}");
		}
		closedir(dir);
	}
	json_raw(&json, "]");
	if (json.overflow) copy_text(gpu_json, sizeof(gpu_json), "[]");
	return gpu_json;
}

double lt_gpu_temperature(void)
{
	DIR *dir = opendir(LT_SYS "/class/hwmon");
	if (dir == NULL) return lt_gpu_nvidia_temperature();
	struct dirent *entry;
	double result = -1;
	while ((entry = readdir(dir)) != NULL)
	{
		if (entry->d_name[0] == '.') continue;
		char path[LT_LARGE];
		char name[LT_SMALL];
		snprintf(path, sizeof(path), LT_SYS "/class/hwmon/%s/name", entry->d_name);
		if (!read_file(path, name, sizeof(name))) continue;
		trim(name);
		if (strcmp(name, "amdgpu") != 0 && strcmp(name, "nouveau") != 0 && strcmp(name, "radeon") != 0 && strcmp(name, "i915") != 0 && strcmp(name, "xe") != 0) continue;
		snprintf(path, sizeof(path), LT_SYS "/class/hwmon/%s/temp1_input", entry->d_name);
		long value = read_number(path, -1);
		if (value > 0)
		{
			result = value / 1000.0;
			break;
		}
	}
	closedir(dir);
	return result > 0 ? result : lt_gpu_nvidia_temperature();
}

const char *lt_input_devices(void)
{
	lt_json json = {input_json, sizeof(input_json), 0, 0};
	input_json[0] = '\0';
	json_raw(&json, "[");
	FILE *file = fopen(LT_PROC "/bus/input/devices", "r");
	int count = 0;
	if (file != NULL)
	{
		char line[LT_LARGE];
		char name[LT_SMALL] = "";
		char handlers[LT_SMALL] = "";
		char abs_bits[LT_SMALL] = "";
		char key_bits[LT_LARGE] = "";
		long bus = 0, vendor = 0, product = 0;
		int has_device = 0;
		while (1)
		{
			char *read = fgets(line, sizeof(line), file);
			if (read == NULL || line[0] == '\n')
			{
				if (has_device)
				{
					int joystick = strstr(handlers, "js") != NULL;
					int mouse = strstr(handlers, "mouse") != NULL;
					int keyboard = strstr(handlers, "kbd") != NULL && strlen(key_bits) > 20;
					int touch = !mouse && strlen(abs_bits) > 0 && strstr(name, "ouch") != NULL;
					const char *kind = joystick ? "gamepad" : touch ? "touchscreen" : mouse ? "mouse" : keyboard ? "keyboard" : "other";
					char ids[32];
					snprintf(ids, sizeof(ids), "%04lx:%04lx", vendor, product);
					if (count++ > 0) json_raw(&json, ",");
					json_raw(&json, "{");
					json_field_string(&json, "name", name, 0);
					json_field_string(&json, "kind", kind, 1);
					json_field_string(&json, "id", ids, 1);
					json_field_bool(&json, "virtual", bus == 0x06 || strstr(name, "Virtual") != NULL, 1);
					json_field_bool(&json, "bluetooth", bus == 0x05, 1);
					json_raw(&json, "}");
				}
				has_device = 0;
				name[0] = handlers[0] = abs_bits[0] = key_bits[0] = '\0';
				bus = vendor = product = 0;
				if (read == NULL) break;
				continue;
			}
			trim(line);
			if (strncmp(line, "I:", 2) == 0)
			{
				has_device = 1;
				char *b = strstr(line, "Bus=");
				char *v = strstr(line, "Vendor=");
				char *p = strstr(line, "Product=");
				if (b) bus = strtol(b + 4, NULL, 16);
				if (v) vendor = strtol(v + 7, NULL, 16);
				if (p) product = strtol(p + 8, NULL, 16);
			}
			else if (strncmp(line, "N: Name=", 8) == 0)
			{
				copy_text(name, sizeof(name), line + 8);
				unquote(name);
			}
			else if (strncmp(line, "H: Handlers=", 12) == 0)
				copy_text(handlers, sizeof(handlers), line + 12);
			else if (strncmp(line, "B: ABS=", 7) == 0)
				copy_text(abs_bits, sizeof(abs_bits), line + 7);
			else if (strncmp(line, "B: KEY=", 7) == 0)
				copy_text(key_bits, sizeof(key_bits), line + 7);
		}
		fclose(file);
	}
	json_raw(&json, "]");
	if (json.overflow) copy_text(input_json, sizeof(input_json), "[]");
	return input_json;
}

const char *lt_network_list(void)
{
	lt_json json = {network_json, sizeof(network_json), 0, 0};
	network_json[0] = '\0';
	json_raw(&json, "[");
	DIR *dir = opendir(LT_SYS "/class/net");
	int count = 0;
	if (dir != NULL)
	{
		struct dirent *entry;
		while ((entry = readdir(dir)) != NULL)
		{
			if (entry->d_name[0] == '.' || strcmp(entry->d_name, "lo") == 0) continue;
			char path[LT_LARGE];
			char state[LT_SMALL] = "unknown";
			snprintf(path, sizeof(path), LT_SYS "/class/net/%s/operstate", entry->d_name);
			if (read_file(path, state, sizeof(state))) trim(state);
			snprintf(path, sizeof(path), LT_SYS "/class/net/%s/wireless", entry->d_name);
			struct stat info;
			int wireless = stat(path, &info) == 0;
			snprintf(path, sizeof(path), LT_SYS "/class/net/%s/device", entry->d_name);
			int physical = stat(path, &info) == 0;
			const char *kind = wireless ? "wifi" : !physical ? "virtual" : strncmp(entry->d_name, "ww", 2) == 0 ? "mobile" : "ethernet";
			if (count++ > 0) json_raw(&json, ",");
			json_raw(&json, "{");
			json_field_string(&json, "name", entry->d_name, 0);
			json_field_string(&json, "kind", kind, 1);
			json_field_bool(&json, "up", strcmp(state, "up") == 0, 1);
			json_raw(&json, "}");
		}
		closedir(dir);
	}
	json_raw(&json, "]");
	if (json.overflow) copy_text(network_json, sizeof(network_json), "[]");
	return network_json;
}

int lt_network_online(void)
{
	DIR *dir = opendir(LT_SYS "/class/net");
	if (dir == NULL) return -1;
	struct dirent *entry;
	int online = 0;
	while ((entry = readdir(dir)) != NULL)
	{
		if (entry->d_name[0] == '.' || strcmp(entry->d_name, "lo") == 0) continue;
		char path[LT_LARGE];
		char state[LT_SMALL];
		snprintf(path, sizeof(path), LT_SYS "/class/net/%s/device", entry->d_name);
		struct stat info;
		if (stat(path, &info) != 0) continue;
		snprintf(path, sizeof(path), LT_SYS "/class/net/%s/operstate", entry->d_name);
		if (!read_file(path, state, sizeof(state))) continue;
		trim(state);
		if (strcmp(state, "up") == 0)
		{
			online = 1;
			break;
		}
	}
	closedir(dir);
	return online;
}


/* Usage */

static double monotonic_seconds(clockid_t clock)
{
	struct timespec now;
	if (clock_gettime(clock, &now) != 0) return -1;
	return now.tv_sec + now.tv_nsec / 1000000000.0;
}

double lt_cpu_usage(void)
{
	static unsigned long long last_total = 0;
	static unsigned long long last_idle = 0;
	static double last_result = -1;
	char buffer[LT_SMALL * 2];
	if (!read_file(LT_PROC "/stat", buffer, sizeof(buffer))) return -1;
	unsigned long long v[8] = {0};
	if (sscanf(buffer, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]) < 4) return -1;
	unsigned long long total = 0;
	for (int i = 0; i < 8; i++)
		total += v[i];
	unsigned long long idle = v[3] + v[4];
	int first = last_total == 0;
	if (!first && total == last_total) return last_result;
	double result = -1;
	if (!first && total > last_total && idle >= last_idle)
		result = 100.0 * (1.0 - (double)(idle - last_idle) / (double)(total - last_total));
	last_total = total;
	last_idle = idle;
	last_result = result < 0 && !first ? 0 : result;
	return last_result;
}

double lt_process_cpu_usage(void)
{
	static double last_time = -1;
	static double last_cpu = 0;
	static double last_result = -1;
	double now = monotonic_seconds(CLOCK_MONOTONIC);
	double cpu = monotonic_seconds(CLOCK_PROCESS_CPUTIME_ID);
	if (now < 0 || cpu < 0) return -1;
	if (last_time >= 0 && now - last_time < 0.05) return last_result;
	last_result = last_time < 0 ? -1 : 100.0 * (cpu - last_cpu) / (now - last_time);
	last_time = now;
	last_cpu = cpu;
	return last_result;
}

static int count_entries(const char *path)
{
	DIR *dir = opendir(path);
	if (dir == NULL) return -1;
	struct dirent *entry;
	int count = 0;
	while ((entry = readdir(dir)) != NULL)
		if (entry->d_name[0] != '.') count++;
	closedir(dir);
	return count;
}

int lt_thread_count(void)
{
	return count_entries(LT_PROC "/self/task");
}

int lt_open_files(void)
{
	int count = count_entries(LT_PROC "/self/fd");
	return count > 0 ? count - 1 : count;
}

int lt_open_files_limit(void)
{
	struct rlimit limit;
	if (getrlimit(RLIMIT_NOFILE, &limit) != 0) return -1;
	return limit.rlim_cur == RLIM_INFINITY || limit.rlim_cur > INT_MAX ? INT_MAX : (int)limit.rlim_cur;
}

int lt_raise_open_files(int wanted)
{
	struct rlimit limit;
	if (getrlimit(RLIMIT_NOFILE, &limit) != 0) return -1;
	rlim_t target = (rlim_t)(wanted < 0 ? 0 : wanted);
	if (limit.rlim_max != RLIM_INFINITY && target > limit.rlim_max) target = limit.rlim_max;
	if (limit.rlim_cur != RLIM_INFINITY && target > limit.rlim_cur)
	{
		limit.rlim_cur = target;
		setrlimit(RLIMIT_NOFILE, &limit);
	}
	return lt_open_files_limit();
}

double lt_cpu_frequency(int highest)
{
	double total = 0;
	int count = 0;
	char path[LT_LARGE];
	for (int i = 0; i < 1024; i++)
	{
		snprintf(path, sizeof(path), LT_SYS "/devices/system/cpu/cpu%d/cpufreq/%s", i, highest ? "cpuinfo_max_freq" : "scaling_cur_freq");
		long value = read_number(path, -1);
		if (value < 0)
		{
			snprintf(path, sizeof(path), LT_SYS "/devices/system/cpu/cpu%d", i);
			struct stat info;
			if (stat(path, &info) != 0) break;
			continue;
		}
		if (highest)
		{
			if (value > total) total = value;
			count = 1;
		}
		else
		{
			total += value;
			count++;
		}
	}
	return count > 0 ? total / count / 1000.0 : -1;
}

static char governor[LT_SMALL];

const char *lt_cpu_governor(void)
{
	governor[0] = '\0';
	if (read_file(LT_SYS "/devices/system/cpu/cpu0/cpufreq/scaling_governor", governor, sizeof(governor))) trim(governor);
	return governor;
}

int lt_cpu_throttled(void)
{
	static long last = -1;
	long total = 0;
	int found = 0;
	char path[LT_LARGE];
	for (int i = 0; i < 1024; i++)
	{
		snprintf(path, sizeof(path), LT_SYS "/devices/system/cpu/cpu%d/thermal_throttle/core_throttle_count", i);
		long value = read_number(path, -1);
		if (value < 0) break;
		total += value;
		found = 1;
	}
	if (!found) return -1;
	int result = last >= 0 && total > last;
	last = total;
	return result;
}

/* NVIDIA cards only tell their use through NVML, which comes with the driver */

typedef void *lt_nvml_device;
typedef struct
{
	unsigned int gpu;
	unsigned int memory;
} lt_nvml_utilization;
typedef struct
{
	unsigned long long total;
	unsigned long long free;
	unsigned long long used;
} lt_nvml_memory;

static lt_nvml_device nvml_device = NULL;
static int (*nvml_utilization)(lt_nvml_device, lt_nvml_utilization *) = NULL;
static int (*nvml_memory)(lt_nvml_device, lt_nvml_memory *) = NULL;
static int (*nvml_temperature)(lt_nvml_device, int, unsigned int *) = NULL;

static int nvml(void)
{
	static int state = 0;
	if (state != 0) return state > 0;
	state = -1;
	struct stat info;
	if (stat(LT_PROC "/driver/nvidia/version", &info) != 0) return 0;
	void *library = dlopen("libnvidia-ml.so.1", RTLD_LAZY | RTLD_LOCAL);
	if (library == NULL) return 0;
	int (*init)(void);
	int (*by_index)(unsigned int, lt_nvml_device *);
	*(void **)&init = dlsym(library, "nvmlInit_v2");
	*(void **)&by_index = dlsym(library, "nvmlDeviceGetHandleByIndex_v2");
	*(void **)&nvml_utilization = dlsym(library, "nvmlDeviceGetUtilizationRates");
	*(void **)&nvml_memory = dlsym(library, "nvmlDeviceGetMemoryInfo");
	*(void **)&nvml_temperature = dlsym(library, "nvmlDeviceGetTemperature");
	if (init == NULL || by_index == NULL || init() != 0 || by_index(0, &nvml_device) != 0)
	{
		dlclose(library);
		return 0;
	}
	state = 1;
	return 1;
}

static long card_number(const char *name)
{
	long result = -1;
	DIR *dir = opendir(LT_SYS "/class/drm");
	if (dir == NULL) return -1;
	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL)
	{
		if (strncmp(entry->d_name, "card", 4) != 0 || strchr(entry->d_name, '-') != NULL) continue;
		char path[LT_LARGE];
		snprintf(path, sizeof(path), LT_SYS "/class/drm/%s/device/%s", entry->d_name, name);
		long value = read_number(path, -1);
		if (value > result) result = value;
	}
	closedir(dir);
	return result;
}

double lt_gpu_usage(void)
{
	long busy = card_number("gpu_busy_percent");
	if (busy >= 0) return busy > 100 ? 100 : busy;
	if (nvml() && nvml_utilization != NULL)
	{
		lt_nvml_utilization use = {0, 0};
		if (nvml_utilization(nvml_device, &use) == 0) return use.gpu;
	}
	return -1;
}

double lt_gpu_memory(int total)
{
	long value = card_number(total ? "mem_info_vram_total" : "mem_info_vram_used");
	if (value >= 0) return value / 1048576.0;
	if (nvml() && nvml_memory != NULL)
	{
		lt_nvml_memory memory = {0, 0, 0};
		if (nvml_memory(nvml_device, &memory) == 0) return (total ? memory.total : memory.used) / 1048576.0;
	}
	return -1;
}

double lt_gpu_nvidia_temperature(void)
{
	unsigned int value = 0;
	if (nvml() && nvml_temperature != NULL && nvml_temperature(nvml_device, 0, &value) == 0 && value > 0) return value;
	return -1;
}

/* Time the GPU worked for this process, which Mesa drivers write for each open device */
double lt_process_gpu_usage(void)
{
	static double last_time = -1;
	static double last_busy = 0;
	static double last_result = -1;
	double now = monotonic_seconds(CLOCK_MONOTONIC);
	if (last_time >= 0 && now - last_time < 0.05) return last_result;

	unsigned long clients[32];
	int client_count = 0;
	double busy = 0;
	int found = 0;
	DIR *dir = opendir(LT_PROC "/self/fdinfo");
	if (dir == NULL) return -1;
	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL)
	{
		if (entry->d_name[0] == '.') continue;
		char path[LT_LARGE];
		char text[LT_LARGE];
		snprintf(path, sizeof(path), LT_PROC "/self/fdinfo/%s", entry->d_name);
		if (!read_file(path, text, sizeof(text))) continue;
		char *client = strstr(text, "drm-client-id:");
		if (client == NULL) continue;
		unsigned long id = strtoul(client + 14, NULL, 10);
		int repeated = 0;
		for (int i = 0; i < client_count; i++)
			if (clients[i] == id) repeated = 1;
		if (repeated) continue;
		if (client_count < 32) clients[client_count++] = id;
		static const char *const engines[] = {"drm-engine-gfx:", "drm-engine-render:", "drm-engine-3d:", "drm-engine-gpu:", "drm-engine-fragment:"};
		for (size_t i = 0; i < sizeof(engines) / sizeof(engines[0]); i++)
		{
			char *engine = strstr(text, engines[i]);
			if (engine == NULL) continue;
			busy += strtod(engine + strlen(engines[i]), NULL) / 1000000000.0;
			found = 1;
			break;
		}
	}
	closedir(dir);
	if (!found) return -1;
	last_result = last_time < 0 ? -1 : 100.0 * (busy - last_busy) / (now - last_time);
	if (last_time >= 0 && last_result < 0) last_result = 0;
	if (last_result > 100) last_result = 100;
	last_time = now;
	last_busy = busy;
	return last_result;
}

/* Pressure */

double lt_pressure(int resource, int full, int seconds)
{
	static const char *const files[] = {LT_PROC "/pressure/cpu", LT_PROC "/pressure/memory", LT_PROC "/pressure/io"};
	if (resource < 0 || resource > 2) return -1;
	char buffer[LT_SMALL * 2];
	if (!read_file(files[resource], buffer, sizeof(buffer))) return -1;
	char *line = strstr(buffer, full ? "full " : "some ");
	if (line == NULL) return -1;
	const char *name = seconds <= 10 ? "avg10=" : seconds <= 60 ? "avg60=" : "avg300=";
	char *value = strstr(line, name);
	return value == NULL ? -1 : strtod(value + strlen(name), NULL);
}

double lt_swap_used(void)
{
	double total = meminfo("SwapTotal");
	double left = meminfo("SwapFree");
	return total < 0 || left < 0 ? -1 : total - left;
}

/* Sensors and devices with their own battery */

static char sensors_json[LT_LARGE * 4];
static char supplies_json[LT_LARGE * 2];

static void json_field_decimal(lt_json *json, const char *name, double value, int comma)
{
	char number[64];
	if (comma) json_raw(json, ",");
	json_string(json, name);
	long long hundredths = (long long)(value * 100 + (value < 0 ? -0.5 : 0.5));
	long long rest = hundredths < 0 ? -hundredths : hundredths;
	snprintf(number, sizeof(number), ":%s%lld.%02lld", hundredths < 0 ? "-" : "", rest / 100, rest % 100);
	json_raw(json, number);
}

const char *lt_sensors(void)
{
	static const struct
	{
		const char *prefix;
		const char *kind;
		double divisor;
	} kinds[] = {{"temp", "temperature", 1000}, {"fan", "fan", 1}, {"power", "power", 1000000}};
	lt_json json = {sensors_json, sizeof(sensors_json), 0, 0};
	sensors_json[0] = '\0';
	json_raw(&json, "[");
	int count = 0;
	DIR *dir = opendir(LT_SYS "/class/hwmon");
	if (dir != NULL)
	{
		struct dirent *entry;
		while ((entry = readdir(dir)) != NULL)
		{
			if (entry->d_name[0] == '.') continue;
			char path[LT_LARGE];
			char chip[LT_SMALL] = "";
			snprintf(path, sizeof(path), LT_SYS "/class/hwmon/%s/name", entry->d_name);
			if (read_file(path, chip, sizeof(chip))) trim(chip);
			for (size_t k = 0; k < sizeof(kinds) / sizeof(kinds[0]); k++)
			{
				int missing = 0;
				for (int i = 1; i <= 32 && missing < 3; i++)
				{
					snprintf(path, sizeof(path), LT_SYS "/class/hwmon/%s/%s%d_input", entry->d_name, kinds[k].prefix, i);
					long value = read_number(path, LONG_MIN);
					if (value == LONG_MIN && k == 2)
					{
						snprintf(path, sizeof(path), LT_SYS "/class/hwmon/%s/%s%d_average", entry->d_name, kinds[k].prefix, i);
						value = read_number(path, LONG_MIN);
					}
					if (value == LONG_MIN)
					{
						missing++;
						continue;
					}
					missing = 0;
					char label[LT_SMALL] = "";
					snprintf(path, sizeof(path), LT_SYS "/class/hwmon/%s/%s%d_label", entry->d_name, kinds[k].prefix, i);
					if (read_file(path, label, sizeof(label))) trim(label);
					if (count++ > 0) json_raw(&json, ",");
					json_raw(&json, "{");
					json_field_string(&json, "chip", chip, 0);
					json_field_string(&json, "label", label, 1);
					json_field_string(&json, "kind", kinds[k].kind, 1);
					json_field_decimal(&json, "value", value / kinds[k].divisor, 1);
					json_raw(&json, "}");
				}
			}
		}
		closedir(dir);
	}
	json_raw(&json, "]");
	if (json.overflow) copy_text(sensors_json, sizeof(sensors_json), "[]");
	return sensors_json;
}

static int supply_text(const char *supply, const char *name, char *buffer, size_t size)
{
	char path[LT_LARGE];
	snprintf(path, sizeof(path), LT_SYS "/class/power_supply/%s/%s", supply, name);
	buffer[0] = '\0';
	if (!read_file(path, buffer, size)) return 0;
	trim(buffer);
	return 1;
}

static int contains_any(const char *text, const char *const *words)
{
	for (; *words != NULL; words++)
		if (strcasestr(text, *words) != NULL) return 1;
	return 0;
}

const char *lt_device_batteries(void)
{
	static const char *const pads[] = {"controller", "gamepad", "joystick", "xpadneo", "dualsense", "dualshock", "joy-con", "nintendo", "8bitdo", "xbox", "wiimote", NULL};
	static const char *const mice[] = {"mouse", "trackball", NULL};
	static const char *const keyboards[] = {"keyboard", "keybd", NULL};
	static const char *const headsets[] = {"headset", "headphone", "buds", NULL};
	lt_json json = {supplies_json, sizeof(supplies_json), 0, 0};
	supplies_json[0] = '\0';
	json_raw(&json, "[");
	int count = 0;
	DIR *dir = opendir(LT_SYS "/class/power_supply");
	if (dir != NULL)
	{
		struct dirent *entry;
		while ((entry = readdir(dir)) != NULL)
		{
			if (entry->d_name[0] == '.') continue;
			char text[LT_SMALL];
			if (!supply_text(entry->d_name, "type", text, sizeof(text)) || strcmp(text, "Battery") != 0) continue;
			if (!supply_text(entry->d_name, "scope", text, sizeof(text)) || strcmp(text, "Device") != 0) continue;

			char model[LT_SMALL];
			supply_text(entry->d_name, "model_name", model, sizeof(model));
			int level = -1;
			if (supply_text(entry->d_name, "capacity", text, sizeof(text)) && text[0] != '\0') level = atoi(text);
			else if (supply_text(entry->d_name, "capacity_level", text, sizeof(text)))
			{
				if (strcmp(text, "Full") == 0) level = 100;
				else if (strcmp(text, "High") == 0) level = 75;
				else if (strcmp(text, "Normal") == 0) level = 50;
				else if (strcmp(text, "Low") == 0) level = 20;
				else if (strcmp(text, "Critical") == 0) level = 5;
			}
			supply_text(entry->d_name, "status", text, sizeof(text));
			int charging = strcmp(text, "Charging") == 0;

			char both[LT_SMALL * 3];
			snprintf(both, sizeof(both), "%s %s", entry->d_name, model);
			const char *kind = contains_any(both, pads) ? "gamepad" : contains_any(both, keyboards) ? "keyboard" : contains_any(both, mice) ? "mouse" : contains_any(both, headsets) ? "headset" : "other";
			if (count++ > 0) json_raw(&json, ",");
			json_raw(&json, "{");
			json_field_string(&json, "id", entry->d_name, 0);
			json_field_string(&json, "name", model[0] != '\0' ? model : entry->d_name, 1);
			json_field_string(&json, "kind", kind, 1);
			json_field_number(&json, "level", level, 1);
			json_field_bool(&json, "charging", charging, 1);
			json_raw(&json, "}");
		}
		closedir(dir);
	}
	json_raw(&json, "]");
	if (json.overflow) copy_text(supplies_json, sizeof(supplies_json), "[]");
	return supplies_json;
}

/* Shows a file selected in the file manager */
int lt_reveal(const char *path)
{
	if (path == NULL || path[0] == '\0') return 0;
	char full[PATH_MAX];
	if (realpath(path, full) == NULL) return 0;

	if (lt_command_exists("dbus-send"))
	{
		static const char hex[] = "0123456789ABCDEF";
		char *item = malloc(strlen(full) * 3 + 32);
		if (item != NULL)
		{
			size_t length = (size_t)sprintf(item, "array:string:file://");
			for (const unsigned char *c = (const unsigned char *)full; *c != '\0'; c++)
			{
				if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || strchr("/-_.~", *c) != NULL)
				{
					item[length++] = (char)*c;
					continue;
				}
				item[length++] = '%';
				item[length++] = hex[*c >> 4];
				item[length++] = hex[*c & 15];
			}
			item[length] = '\0';
			char *argv[] = {(char *)"dbus-send", (char *)"--session", (char *)"--print-reply", (char *)"--reply-timeout=1500", (char *)"--dest=org.freedesktop.FileManager1", (char *)"/org/freedesktop/FileManager1", (char *)"org.freedesktop.FileManager1.ShowItems", item, (char *)"string:", NULL};
			pid_t child = spawn(argv, 0);
			int status = 1;
			if (child > 0) waitpid(child, &status, 0);
			free(item);
			if (child > 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0) return 1;
		}
	}

	struct stat info;
	if (stat(full, &info) == 0 && !S_ISDIR(info.st_mode))
	{
		char *slash = strrchr(full, '/');
		if (slash != NULL && slash != full) *slash = '\0';
	}
	return lt_open(full);
}
