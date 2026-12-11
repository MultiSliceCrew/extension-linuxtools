package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

typedef InputDeviceInfo =
{
	var name:String;
	var kind:String;
	var id:String;
	var virtual:Bool;
	var bluetooth:Bool;
}

class InputDevices
{
	public static function list():Array<InputDeviceInfo>
	{
		#if (cpp && linux && !android)
		try
		{
			final result:Null<Array<InputDeviceInfo>> = haxe.Json.parse(NativeLinux.inputDevices().toString());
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

	public static function ofKind(kind:String):Array<InputDeviceInfo>
	{
		return list().filter(device -> device.kind == kind);
	}

	public static function gamepads(includeVirtual:Bool = true):Array<InputDeviceInfo>
	{
		return ofKind("gamepad").filter(device -> includeVirtual || !device.virtual);
	}

	public static function hasTouchscreen():Bool
	{
		return ofKind("touchscreen").length > 0;
	}

	public static function hasKeyboard():Bool
	{
		return ofKind("keyboard").length > 0;
	}

	public static function hasMouse():Bool
	{
		return ofKind("mouse").length > 0;
	}

	public static function steamInputActive():Bool
	{
		for (device in gamepads())
			if (device.id.indexOf("28de:") == 0 && device.virtual) return true;
		return false;
	}
}
