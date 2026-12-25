#ifndef LINUXTOOLS_H
#define LINUXTOOLS_H

#ifdef __cplusplus
extern "C" {
#endif

const char *lt_os_name(void);
const char *lt_os_id(void);
const char *lt_os_version(void);
const char *lt_kernel(void);
const char *lt_arch(void);
const char *lt_hostname(void);
const char *lt_username(void);
const char *lt_cpu_model(void);
int lt_cpu_cores(void);
double lt_memory_total(void);
double lt_memory_available(void);
double lt_process_memory(void);
double lt_process_peak_memory(void);
double lt_uptime(void);
double lt_load_average(void);

const char *lt_session_type(void);
const char *lt_desktop(void);
int lt_is_steam_deck(void);
int lt_is_gamescope(void);
const char *lt_sandbox(void);
int lt_dark_mode(void);

int lt_battery_level(void);
int lt_battery_state(void);
int lt_on_ac(void);
double lt_cpu_temperature(void);

const char *lt_xdg_dir(int kind);
const char *lt_user_dir(const char *name);
const char *lt_executable_path(void);

int lt_command_exists(const char *name);
int lt_open(const char *target);
int lt_notify(const char *title, const char *body, const char *icon, int urgency, int timeout);
int lt_run(const char *command);

int lt_gamemode_available(void);
int lt_gamemode_request(int start);
int lt_gamemode_status(void);

int lt_instance_lock(const char *name);
void lt_instance_unlock(void);

int lt_get_priority(void);
int lt_set_priority(int value);
int lt_inhibit_sleep(const char *reason);
void lt_release_sleep(void);

int lt_crash_handler(const char *path);
const char *lt_last_crash(void);

const char *lt_gpu_list(void);
double lt_gpu_temperature(void);

const char *lt_input_devices(void);

int lt_network_online(void);
const char *lt_network_list(void);

double lt_cpu_usage(void);
double lt_process_cpu_usage(void);
double lt_cpu_frequency(int highest);
const char *lt_cpu_governor(void);
int lt_cpu_throttled(void);
int lt_thread_count(void);
int lt_open_files(void);
int lt_open_files_limit(void);
int lt_raise_open_files(int wanted);
double lt_gpu_usage(void);
double lt_gpu_memory(int total);
double lt_process_gpu_usage(void);
double lt_gpu_nvidia_temperature(void);

double lt_pressure(int resource, int full, int seconds);
double lt_swap_used(void);

const char *lt_sensors(void);
const char *lt_device_batteries(void);

int lt_reveal(const char *path);

#ifdef __cplusplus
}
#endif

#endif
