package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

typedef NetworkInterfaceInfo =
{
	var name:String;
	var kind:String;
	var up:Bool;
}

class Network
{
	public static function online():Null<Bool>
	{
		#if (cpp && linux && !android)
		final value:Int = NativeLinux.networkOnline();
		return value < 0 ? null : value == 1;
		#else
		return null;
		#end
	}

	public static function interfaces():Array<NetworkInterfaceInfo>
	{
		#if (cpp && linux && !android)
		try
		{
			final result:Null<Array<NetworkInterfaceInfo>> = haxe.Json.parse(NativeLinux.networkList().toString());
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

	public static function connectionKind():String
	{
		var best:String = "none";
		for (item in interfaces())
		{
			if (!item.up || item.kind == "virtual") continue;
			if (item.kind == "ethernet") return "ethernet";
			if (item.kind == "wifi") best = "wifi";
			else if (best == "none") best = item.kind;
		}
		return best;
	}
}
