using System.IO;
using System.Net.Http;
using System.Security.Cryptography;
using System.Windows;

namespace GreenTechUP.Launcher;

public partial class MainWindow
{
    private bool syncing;
    private void SelectTemporal(object sender, RoutedEventArgs e)
    {
        ScaleMethod.SelectedIndex=6;
        Generation.SelectedIndex=3;
        SetStatus("DLSS Quality + FSR 3.1 FG ×2   ·   Экспериментальный профиль захвата");
    }

    private void UpdateTemporal(bool scaleChanged)
    {
        if (syncing) return;
        syncing=true;
        try
        {
            if (scaleChanged && ScaleMethod.SelectedIndex==6 && Generation.SelectedIndex is 1 or 2)
                Generation.SelectedIndex=3;
            if (!scaleChanged && Generation.SelectedIndex==3 && ScaleMethod.SelectedIndex!=6)
                ScaleMethod.SelectedIndex=0;
            if (scaleChanged && Generation.SelectedIndex==3 && ScaleMethod.SelectedIndex is >0 and <6)
                Generation.SelectedIndex=0;
            if (!scaleChanged && Generation.SelectedIndex is 1 or 2 && ScaleMethod.SelectedIndex==6)
                ScaleMethod.SelectedIndex=0;
            bool fg=Generation.SelectedIndex==3;
            bool plugin=fg || ScaleMethod.SelectedIndex==6;
            if (fg) DoubleRate.IsChecked=true;
            Rates.IsEnabled=!plugin && Generation.SelectedIndex!=0;
            Sharp.IsEnabled=ScaleMethod.SelectedIndex is 4 or 5;
            RateHint.Text=plugin
                ? "Экспериментальный захват. Движение оценено по кадрам, глубина условная. Возможны шлейфы."
                : "Множитель задаёт максимум. VSync ограничивает вывод частотой монитора.";
            KeyHint.Text=plugin
                ? "F11 — полный экран   ·   V — VSync\nПробел — пауза   ·   Esc — выход\nСмена профиля после остановки."
                : "G — генерация   ·   X — множитель\nF — фильтр   ·   V — VSync   ·   F11 — экран\nПробел — пауза   ·   Esc — выход";
        }
        finally { syncing=false; }
    }

    private static async Task<bool> Matches(string path,string hash)
    {
        if (!File.Exists(path)) return false;
        await using var file=File.OpenRead(path);
        return Convert.ToHexString(await SHA256.HashDataAsync(file)).Equals(hash,StringComparison.OrdinalIgnoreCase);
    }

    private async Task<bool> EnsureTemporalAsync(bool sr,bool fg)
    {
        var root=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"GreenTechUP","Temporal","v1");
        var files=new List<(string name,string hash,string url)>();
        if (sr)
        {
            files.Add(("sl.interposer.dll", "8be2c8f9810662b0ba7e8fb6ee6821a055873fabc48d60dda2b8c6455be95476","https://media.githubusercontent.com/media/NVIDIA-RTX/Streamline/fbe73ba0dc817da8db877c62038d415816209139/bin/x64/sl.interposer.dll"));
            files.Add(("sl.common.dll", "0015724f5bd5cdb524674d376bb3acf7c189cc7d54d8218eab444c0223e23546","https://media.githubusercontent.com/media/NVIDIA-RTX/Streamline/fbe73ba0dc817da8db877c62038d415816209139/bin/x64/sl.common.dll"));
            files.Add(("sl.dlss.dll", "b346c95ee26ba815bee751ce11ae196c534c294ac30123030a02c167a0d7afd4","https://media.githubusercontent.com/media/NVIDIA-RTX/Streamline/fbe73ba0dc817da8db877c62038d415816209139/bin/x64/sl.dlss.dll"));
            files.Add(("nvngx_dlss.dll", "83de996b1589957d6bfb3df77e2f2ba7821f1014c73cfc5f8315241a0e4d3253","https://media.githubusercontent.com/media/NVIDIA-RTX/Streamline/fbe73ba0dc817da8db877c62038d415816209139/bin/x64/nvngx_dlss.dll"));
        }
        if (fg) files.Add(("amd_fidelityfx_dx12.dll","5672EE4202AA5417E23369D548A140652367494299A7678B42AA5B3395F76AD7","https://raw.githubusercontent.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/54fbaafdc34716811751bea5032700e78f5a0f33/PrebuiltSignedDLL/amd_fidelityfx_dx12.dll"));
        Directory.CreateDirectory(root);
        ScaleMethod.IsEnabled=Generation.IsEnabled=TemporalPreset.IsEnabled=Sources.IsEnabled=RefreshButton.IsEnabled=false;
        try
        {
            bool consent=false;
            foreach (var file in files)
            {
                var path=Path.Combine(root,file.name);
                if (await Matches(path,file.hash)) continue;
                if (!consent)
                {
                    var libraries=sr ? (fg?"NVIDIA Streamline, DLSS и AMD FidelityFX":"NVIDIA Streamline и DLSS") : "AMD FidelityFX";
                    var message=$"Скачать {libraries} из официальных репозиториев GitHub?\n\nФайлы будут проверены по SHA-256 и сохранены в {root}. Папка игры не изменяется.\n\nПрименяются условия поставщиков. Ссылки на лицензии есть в руководстве.";
                    if (MessageBox.Show(this,message,"Компоненты GreenTechUP",MessageBoxButton.YesNo,MessageBoxImage.Question)!=MessageBoxResult.Yes)
                    { SetStatus("Загрузка отменена."); return false; }
                    consent=true;
                }
                SetStatus("Загрузка и проверка   ·   "+file.name);
                string temp=path+"."+Guid.NewGuid().ToString("N")+".part";
                try
                {
                    using var timeout=new CancellationTokenSource(TimeSpan.FromMinutes(5));
                    using var response=await Http.GetAsync(file.url,HttpCompletionOption.ResponseHeadersRead,timeout.Token);
                    response.EnsureSuccessStatusCode();
                    await using (var output=File.Create(temp))
                        await response.Content.CopyToAsync(output,timeout.Token);
                    if (!await Matches(temp,file.hash)) throw new InvalidDataException("Ошибка SHA-256: "+file.name);
                    File.Move(temp,path,true);
                }
                finally { File.Delete(temp); }
            }
            return true;
        }
        finally { ScaleMethod.IsEnabled=Generation.IsEnabled=TemporalPreset.IsEnabled=Sources.IsEnabled=RefreshButton.IsEnabled=true; }
    }
}
