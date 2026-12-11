package extension.linuxtools;

class LinuxTools
{
	public static var supported(get, never):Bool;

	static function get_supported():Bool
	{
		#if (cpp && linux && !android)
		return true;
		#else
		return false;
		#end
	}
}
