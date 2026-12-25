package extension.linuxtools;

#if (sys && linux && !android)
import sys.FileSystem;
import sys.io.File;

using StringTools;
#end

typedef DesktopEntryOptions =
{
	/**
	 * The name of the entry, using only letters, numbers, dots, `-` and `_`, such as `com.mycrew.mygame`.
	 */
	var id:String;

	/**
	 * What the menu shows.
	 */
	var name:String;

	var ?comment:String;

	/**
	 * The program to run. The game itself if not given.
	 */
	var ?executable:String;

	var ?arguments:Array<String>;

	/**
	 * A `.png` or `.svg` file, which is copied to the icons of the user.
	 */
	var ?icon:String;

	/**
	 * `Game` if not given.
	 */
	var ?categories:Array<String>;

	var ?keywords:Array<String>;

	/**
	 * Links that open the game, such as `mygame` for `mygame://room/1234`. The link arrives as an argument.
	 */
	var ?schemes:Array<String>;

	/**
	 * Extensions of the files that open with the game, without the dot. The file arrives as an argument.
	 */
	var ?extensions:Array<String>;
}

/**
 * Puts the game in the applications menu, with its icon, links and files. For games that come in a zip
 * file or an AppImage, since stores and packages do it on their own. Nothing here asks for a password.
 */
class DesktopEntry
{
	/**
	 * Creates the entry, or updates it if it already exists.
	 *
	 * @return Whether it was written
	 */
	public static function install(options:DesktopEntryOptions):Bool
	{
		#if (sys && linux && !android)
		final file:Null<String> = pathOf(options.id);
		if (file == null || options.name == null || options.name.trim() == "") return false;

		final executable:String = options.executable ?? defaultExecutable();
		if (executable == "") return false;

		try
		{
			final types:Array<String> = [for (scheme in options.schemes ?? []) 'x-scheme-handler/${scheme.toLowerCase()}'];
			if (options.extensions != null && options.extensions.length > 0)
			{
				types.push(fileType(options.id));
				writeFileType(options);
			}

			final icon:String = options.icon == null ? "" : installIcon(options.id, options.icon);
			final command:Array<String> = [quote(executable)].concat([for (argument in options.arguments ?? []) quote(argument)]);
			if (types.length > 0) command.push("%u");

			final lines:Array<String> = ["[Desktop Entry]", "Type=Application", "Version=1.0", 'Name=${escape(options.name)}'];
			if (options.comment != null) lines.push('Comment=${escape(options.comment)}');
			lines.push('Exec=${escape(command.join(" "))}');
			if (executable.indexOf("/") >= 0) lines.push('Path=${escape(executable.substr(0, executable.lastIndexOf("/")))}');
			if (icon != "") lines.push('Icon=${escape(icon)}');
			lines.push("Terminal=false");
			lines.push('Categories=${list(options.categories ?? ["Game"])}');
			if (options.keywords != null && options.keywords.length > 0) lines.push('Keywords=${list(options.keywords)}');
			if (types.length > 0) lines.push('MimeType=${list(types)}');

			createFolder(file.substr(0, file.lastIndexOf("/")));
			File.saveContent(file, lines.join("\n") + "\n");
			refresh();
			return true;
		}
		catch (e:Dynamic)
		{
			return false;
		}
		#else
		return false;
		#end
	}

	/**
	 * Deletes the entry, its icon and its file type.
	 */
	public static function remove(id:String):Bool
	{
		#if (sys && linux && !android)
		final file:Null<String> = pathOf(id);
		if (file == null) return false;
		var removed:Bool = false;
		for (path in [file, '${XdgPaths.data()}/mime/packages/$id.xml'].concat([for (type in ["png", "svg"]) iconPath(id, type)]))
		{
			try
			{
				if (!FileSystem.exists(path)) continue;
				FileSystem.deleteFile(path);
				removed = true;
			}
			catch (e:Dynamic) {}
		}
		if (removed) refresh();
		return removed;
		#else
		return false;
		#end
	}

	public static function isInstalled(id:String):Bool
	{
		#if (sys && linux && !android)
		final file:Null<String> = pathOf(id);
		return file != null && FileSystem.exists(file);
		#else
		return false;
		#end
	}

	#if (sys && linux && !android)
	static function pathOf(id:Null<String>):Null<String>
	{
		final data:String = XdgPaths.data();
		if (data == "" || id == null || !~/^[A-Za-z0-9_][A-Za-z0-9._-]*$/.match(id)) return null;
		return '$data/applications/$id.desktop';
	}

	static function defaultExecutable():String
	{
		// Inside an AppImage the program is in a folder that changes every time
		final image:Null<String> = Sys.getEnv("APPIMAGE");
		return image != null && image != "" ? image : XdgPaths.executable();
	}

	static function iconPath(id:String, type:String):String
	{
		return '${XdgPaths.data()}/icons/hicolor/${type == "svg" ? "scalable" : "256x256"}/apps/$id.$type';
	}

	static function installIcon(id:String, source:String):String
	{
		if (!FileSystem.exists(source)) return "";
		final target:String = iconPath(id, source.toLowerCase().endsWith(".svg") ? "svg" : "png");
		createFolder(target.substr(0, target.lastIndexOf("/")));
		File.copy(source, target);
		return target;
	}

	static function fileType(id:String):String
	{
		return 'application/x-${id.toLowerCase()}';
	}

	static function writeFileType(options:DesktopEntryOptions):Void
	{
		final folder:String = '${XdgPaths.data()}/mime/packages';
		createFolder(folder);
		final lines:Array<String> = [
			'<?xml version="1.0" encoding="UTF-8"?>',
			'<mime-info xmlns="http://www.freedesktop.org/standards/shared-mime-info">',
			'\t<mime-type type="${fileType(options.id)}">',
			'\t\t<comment>${options.name.htmlEscape()}</comment>'
		];
		for (extension in options.extensions ?? [])
			lines.push('\t\t<glob pattern="*.${extension.htmlEscape(true)}"/>');
		lines.push("\t</mime-type>");
		lines.push("</mime-info>");
		File.saveContent('$folder/${options.id}.xml', lines.join("\n") + "\n");
	}

	static function refresh():Void
	{
		final data:String = XdgPaths.data();
		final commands:Array<String> = [];
		if (Launcher.commandExists("update-desktop-database")) commands.push('update-desktop-database ${shell('$data/applications')}');
		if (Launcher.commandExists("update-mime-database") && FileSystem.exists('$data/mime/packages')) commands.push('update-mime-database ${shell('$data/mime')}');
		if (commands.length > 0) Launcher.run(commands.join("; "));
	}

	static function shell(text:String):String
	{
		return "'" + text.replace("'", "'\\''") + "'";
	}

	/**
	 * Quotes an argument of `Exec`, which has its own rules besides the ones of every value.
	 */
	static function quote(argument:String):String
	{
		argument = argument.replace("%", "%%");
		if (~/^[A-Za-z0-9_@%+=:,.\/-]+$/.match(argument)) return argument;
		final buffer:StringBuf = new StringBuf();
		buffer.add('"');
		for (i in 0...argument.length)
		{
			final letter:String = argument.charAt(i);
			if (letter == '"' || letter == "`" || letter == "$" || letter == "\\") buffer.add("\\");
			buffer.add(letter);
		}
		buffer.add('"');
		return buffer.toString();
	}

	static function escape(value:String):String
	{
		return value.replace("\\", "\\\\").replace("\n", "\\n").replace("\r", "").replace("\t", "\\t");
	}

	static function list(values:Array<String>):String
	{
		return [for (value in values) escape(value).replace(";", "\\;") + ";"].join("");
	}

	static function createFolder(path:String):Void
	{
		if (!FileSystem.exists(path)) FileSystem.createDirectory(path);
	}
	#end
}
