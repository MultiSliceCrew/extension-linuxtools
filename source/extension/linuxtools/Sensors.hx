package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

enum abstract SensorKind(String) to String from String
{
	/** Celsius **/
	var TEMPERATURE = "temperature";

	/** Turns per minute **/
	var FAN = "fan";

	/** Watts **/
	var POWER = "power";
}

typedef Sensor =
{
	var chip:String;
	var label:String;
	var kind:SensorKind;
	var value:Float;
}

/**
 * Temperatures, fans and power of the parts of the computer.
 */
class Sensors
{
	public static function list():Array<Sensor>
	{
		#if (cpp && linux && !android)
		try
		{
			final result:Null<Array<Sensor>> = haxe.Json.parse(NativeLinux.sensors().toString());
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

	public static function ofKind(kind:SensorKind):Array<Sensor>
	{
		return list().filter(sensor -> sensor.kind == kind);
	}

	/**
	 * The highest temperature in Celsius, or -1 if there are no sensors.
	 */
	public static function hottest():Float
	{
		var result:Float = -1;
		for (sensor in ofKind(TEMPERATURE))
			if (sensor.value > result && sensor.value < 150) result = sensor.value;
		return result;
	}
}
