using GreenTechUP.Launcher;
using System.Text;

var dir = Directory.CreateTempSubdirectory();
try
{
    var file = Path.Combine(dir.FullName, "game.ini");
    var original = "\uFEFFDrawDistance = 400.0 ; мир\r\n[Video]\r\nShadows=1\nOther=77";
    File.WriteAllText(file, original);
    var ini = new GraphicsIni(file);
    if (ini.Fields.Count != 2) throw new Exception("Key detection");
    try { ini.Save(["2\nOther=1", "1"]); throw new Exception("Injection"); }
    catch (InvalidDataException) {}
    var backup = ini.Save(["75", "0"]);
    if (!File.ReadAllBytes(backup).SequenceEqual(Encoding.UTF8.GetBytes(original)) ||
        !File.ReadAllBytes(file).SequenceEqual(Encoding.UTF8.GetBytes(original.Replace("400.0", "75").Replace("Shadows=1","Shadows=0"))))
        throw new Exception("Backup or edit");
    try { ini.Save(["500", "0"]); throw new Exception("Stale write"); }
    catch (IOException) {}
    File.WriteAllText(file, "Unknown=5");
    try { _ = new GraphicsIni(file); throw new Exception("Unknown file"); }
    catch (InvalidDataException) {}
}
finally { dir.Delete(true); }
