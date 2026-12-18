using System.IO;
using System.Text;
using System.Text.RegularExpressions;

namespace GreenTechUP.Launcher;

internal sealed class GraphicsIni
{
    internal sealed record Field(string Label, int Offset, string Original);
    internal List<Field> Fields { get; } = new();
    private readonly string path;
    private readonly byte[] bytes;

    private static readonly Dictionary<string,string> Labels = new(StringComparer.OrdinalIgnoreCase)
    {
        ["DrawDistance"] = "Дальность прорисовки",
        ["ViewDistance"] = "Дальность обзора",
        ["ShadowQuality"] = "Качество теней",
        ["Shadows"] = "Тени",
        ["ShadowDistance"] = "Дальность теней",
        ["TextureQuality"] = "Текстуры",
        ["VSync"] = "Вертикальная синхронизация",
        ["FrameLimit"] = "Лимит FPS",
        ["AntiAliasing"] = "Сглаживание"
    };

    // Latin-1 is a reversible byte mapping. Only ASCII numeric spans are replaced.
    internal GraphicsIni(string file)
    {
        path = file;
        if (!string.Equals(Path.GetExtension(file), ".ini", StringComparison.OrdinalIgnoreCase)
            || new FileInfo(file).Length > 1024 * 1024)
            throw new InvalidDataException("Выберите INI размером до 1 МБ.");
        bytes = File.ReadAllBytes(path);
        if (bytes.Contains((byte)0)) throw new InvalidDataException("Двоичный файл или UTF-16 не поддерживается.");
        var text = Encoding.Latin1.GetString(bytes);
        var section = "";
        var offset = text.StartsWith("\u00EF\u00BB\u00BF", StringComparison.Ordinal) ? 3 : 0;
        foreach (var line in text[offset..].Split('\n'))
        {
            var trimmed = line.Trim();
            if (trimmed.StartsWith('[')) section = trimmed.Split(']')[0] + "]";
            var match = Regex.Match(line, @"^\s*(\w+)\s*=\s*([0-9]{1,7}(?:\.[0-9]{1,6})?)\s*(?:[;#].*)?$");
            var key = match.Groups[1].Value;
            if (match.Success && Labels.TryGetValue(key, out var label))
            {
                var value = match.Groups[2];
                Fields.Add(new($"{label}  ·  {section} {key}", offset + value.Index, value.Value));
                if (Fields.Count > 64) throw new InvalidDataException("Слишком много параметров.");
            }
            offset += line.Length + 1;
        }
        if (Fields.Count == 0) throw new InvalidDataException("Знакомых числовых параметров графики нет. Файл не изменён.");
    }

    internal string Save(string[] values)
    {
        if (values.Length != Fields.Count) throw new InvalidDataException();
        var text = new StringBuilder(Encoding.Latin1.GetString(bytes));
        var changed = false;
        for (int i = Fields.Count - 1; i >= 0; i--)
        {
            var field = Fields[i];
            if (values[i] == field.Original) continue;
            if (!Regex.IsMatch(values[i], @"\A[0-9]{1,7}(?:\.[0-9]{1,6})?\z"))
                throw new InvalidDataException("Укажите неотрицательное число с точкой для дробной части.");
            text.Remove(field.Offset, field.Original.Length).Insert(field.Offset, values[i]);
            changed = true;
        }
        if (!changed) throw new InvalidDataException("Значения не менялись.");
        var temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        var backup = path + "." + DateTime.Now.ToString("yyyyMMdd-HHmmss-fffffff") + ".bak";
        try
        {
            File.WriteAllBytes(temp, Encoding.Latin1.GetBytes(text.ToString()));
            if (!File.ReadAllBytes(path).SequenceEqual(bytes))
                throw new IOException("Файл изменился. Откройте его заново.");
            File.Replace(temp, path, backup);
            return backup;
        }
        finally { File.Delete(temp); }
    }
}
