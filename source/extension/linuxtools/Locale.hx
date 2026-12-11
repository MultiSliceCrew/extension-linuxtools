package extension.linuxtools;

class Locale
{
	public static function raw():String
	{
		#if (sys && linux && !android)
		for (name in ["LC_ALL", "LC_MESSAGES", "LANG"])
		{
			final value:Null<String> = Sys.getEnv(name);
			if (value != null && value.length > 0 && value != "C" && value != "POSIX") return value;
		}
		#end
		return "en_US.UTF-8";
	}

	public static function code():String
	{
		var value:String = raw();
		final dot:Int = value.indexOf(".");
		if (dot >= 0) value = value.substr(0, dot);
		final at:Int = value.indexOf("@");
		if (at >= 0) value = value.substr(0, at);
		return StringTools.replace(value, "_", "-");
	}

	public static function language():String
	{
		return code().split("-")[0];
	}

	public static function preferredLanguages():Array<String>
	{
		final result:Array<String> = [];
		#if (sys && linux && !android)
		final list:Null<String> = Sys.getEnv("LANGUAGE");
		if (list != null)
			for (item in list.split(":"))
				if (item.length > 0) result.push(StringTools.replace(item.split(".")[0], "_", "-"));
		#end
		if (!result.contains(code())) result.push(code());
		return result;
	}

	public static function timezone():String
	{
		#if (sys && linux && !android)
		final env:Null<String> = Sys.getEnv("TZ");
		if (env != null && env.length > 0) return StringTools.startsWith(env, ":") ? env.substr(1) : env;
		try
		{
			final text:String = StringTools.trim(sys.io.File.getContent("/etc/timezone"));
			if (text.length > 0) return text;
		}
		catch (e:Dynamic) {}
		try
		{
			final target:String = sys.FileSystem.fullPath("/etc/localtime");
			final marker:Int = target.indexOf("zoneinfo/");
			if (marker >= 0) return target.substr(marker + 9);
		}
		catch (e:Dynamic) {}
		#end
		return "UTC";
	}

	public static function uses24HourClock():Bool
	{
		final region:String = code().split("-")[1] ?? "";
		return !["US", "CA", "AU", "NZ", "PH", "IN", "EG", "SA", "PK"].contains(region);
	}
}
