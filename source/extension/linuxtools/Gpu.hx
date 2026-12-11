package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

typedef GpuInfo =
{
	var card:String;
	var vendor:String;
	var id:String;
	var driver:String;
	var vram:Float;
	var primary:Bool;
}

class Gpu
{
	public static function list():Array<GpuInfo>
	{
		#if (cpp && linux && !android)
		try
		{
			final result:Null<Array<GpuInfo>> = haxe.Json.parse(NativeLinux.gpuList().toString());
			return result ?? [];
		}
		catch (e:Dynamic)
		{
			return [];
		}
		#else
		return [];
		#end
	}

	public static function primary():Null<GpuInfo>
	{
		final all:Array<GpuInfo> = list();
		for (gpu in all)
			if (gpu.primary) return gpu;
		return all.length > 0 ? all[0] : null;
	}

	public static function isHybrid():Bool
	{
		return list().length > 1;
	}

	public static function isVirtual():Bool
	{
		final gpu:Null<GpuInfo> = primary();
		return gpu != null && (gpu.vendor == "VirtIO" || gpu.vendor == "VMware" || gpu.vendor == "VirtualBox");
	}

	public static function usesNvidiaProprietary():Bool
	{
		for (gpu in list())
			if (gpu.vendor == "NVIDIA" && gpu.driver == "nvidia") return true;
		return false;
	}

	public static function prefersDiscrete():Bool
	{
		#if sys
		return Sys.getEnv("DRI_PRIME") == "1" || Sys.getEnv("__NV_PRIME_RENDER_OFFLOAD") == "1";
		#else
		return false;
		#end
	}

	public static function temperature():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.gpuTemperature();
		#else
		return -1;
		#end
	}

	public static function vramMegabytes():Int
	{
		final gpu:Null<GpuInfo> = primary();
		return gpu != null ? Std.int(gpu.vram / (1024 * 1024)) : 0;
	}
}
