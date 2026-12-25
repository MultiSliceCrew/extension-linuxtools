package extension.linuxtools.native;

#if (cpp && linux && !android)
@:buildXml('<include name="${haxelib:extension-linuxtools}/project/Build.xml" />')
@:include("linuxtools.h")
extern class NativeLinux
{
	@:native("lt_os_name") static function osName():cpp.ConstCharStar;
	@:native("lt_os_id") static function osId():cpp.ConstCharStar;
	@:native("lt_os_version") static function osVersion():cpp.ConstCharStar;
	@:native("lt_kernel") static function kernel():cpp.ConstCharStar;
	@:native("lt_arch") static function arch():cpp.ConstCharStar;
	@:native("lt_hostname") static function hostname():cpp.ConstCharStar;
	@:native("lt_username") static function username():cpp.ConstCharStar;
	@:native("lt_cpu_model") static function cpuModel():cpp.ConstCharStar;
	@:native("lt_cpu_cores") static function cpuCores():Int;
	@:native("lt_memory_total") static function memoryTotal():Float;
	@:native("lt_memory_available") static function memoryAvailable():Float;
	@:native("lt_process_memory") static function processMemory():Float;
	@:native("lt_process_peak_memory") static function processPeakMemory():Float;
	@:native("lt_uptime") static function uptime():Float;
	@:native("lt_load_average") static function loadAverage():Float;
	@:native("lt_session_type") static function sessionType():cpp.ConstCharStar;
	@:native("lt_desktop") static function desktop():cpp.ConstCharStar;
	@:native("lt_is_steam_deck") static function isSteamDeck():Int;
	@:native("lt_is_gamescope") static function isGamescope():Int;
	@:native("lt_sandbox") static function sandbox():cpp.ConstCharStar;
	@:native("lt_dark_mode") static function darkMode():Int;
	@:native("lt_battery_level") static function batteryLevel():Int;
	@:native("lt_battery_state") static function batteryState():Int;
	@:native("lt_on_ac") static function onAc():Int;
	@:native("lt_cpu_temperature") static function cpuTemperature():Float;
	@:native("lt_xdg_dir") static function xdgDir(kind:Int):cpp.ConstCharStar;
	@:native("lt_user_dir") static function userDir(name:cpp.ConstCharStar):cpp.ConstCharStar;
	@:native("lt_executable_path") static function executablePath():cpp.ConstCharStar;
	@:native("lt_command_exists") static function commandExists(name:cpp.ConstCharStar):Int;
	@:native("lt_open") static function open(target:cpp.ConstCharStar):Int;
	@:native("lt_notify") static function notify(title:cpp.ConstCharStar, body:cpp.ConstCharStar, icon:cpp.ConstCharStar, urgency:Int, timeout:Int):Int;
	@:native("lt_run") static function run(command:cpp.ConstCharStar):Int;
	@:native("lt_gamemode_available") static function gameModeAvailable():Int;
	@:native("lt_gamemode_request") static function gameModeRequest(start:Int):Int;
	@:native("lt_gamemode_status") static function gameModeStatus():Int;
	@:native("lt_instance_lock") static function instanceLock(name:cpp.ConstCharStar):Int;
	@:native("lt_instance_unlock") static function instanceUnlock():Void;
	@:native("lt_get_priority") static function getPriority():Int;
	@:native("lt_set_priority") static function setPriority(value:Int):Int;
	@:native("lt_inhibit_sleep") static function inhibitSleep(reason:cpp.ConstCharStar):Int;
	@:native("lt_release_sleep") static function releaseSleep():Void;
	@:native("lt_crash_handler") static function crashHandler(path:cpp.ConstCharStar):Int;
	@:native("lt_last_crash") static function lastCrash():cpp.ConstCharStar;
	@:native("lt_gpu_list") static function gpuList():cpp.ConstCharStar;
	@:native("lt_gpu_temperature") static function gpuTemperature():Float;
	@:native("lt_input_devices") static function inputDevices():cpp.ConstCharStar;
	@:native("lt_network_online") static function networkOnline():Int;
	@:native("lt_network_list") static function networkList():cpp.ConstCharStar;
	@:native("lt_cpu_usage") static function cpuUsage():Float;
	@:native("lt_process_cpu_usage") static function processCpuUsage():Float;
	@:native("lt_cpu_frequency") static function cpuFrequency(highest:Int):Float;
	@:native("lt_cpu_governor") static function cpuGovernor():cpp.ConstCharStar;
	@:native("lt_cpu_throttled") static function cpuThrottled():Int;
	@:native("lt_thread_count") static function threadCount():Int;
	@:native("lt_open_files") static function openFiles():Int;
	@:native("lt_open_files_limit") static function openFilesLimit():Int;
	@:native("lt_raise_open_files") static function raiseOpenFiles(wanted:Int):Int;
	@:native("lt_gpu_usage") static function gpuUsage():Float;
	@:native("lt_gpu_memory") static function gpuMemory(total:Int):Float;
	@:native("lt_process_gpu_usage") static function processGpuUsage():Float;
	@:native("lt_pressure") static function pressure(resource:Int, full:Int, seconds:Int):Float;
	@:native("lt_swap_used") static function swapUsed():Float;
	@:native("lt_sensors") static function sensors():cpp.ConstCharStar;
	@:native("lt_device_batteries") static function deviceBatteries():cpp.ConstCharStar;
	@:native("lt_reveal") static function reveal(path:cpp.ConstCharStar):Int;
}
#end
