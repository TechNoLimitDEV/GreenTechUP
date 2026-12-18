using System.Diagnostics;
using System.IO;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace GreenTechUP.Launcher;

public partial class MainWindow
{
    private sealed record Source(string Title, nint Handle, int Id);
    private Process? viewer;

    private void InitializeCapture()
    {
        Sources.Items.Add(new Source("Выберите окно игры…", 0, 0));
        Sources.SelectedIndex = 0;
        ScaleMethod.SelectionChanged += (_, _) => UpdateTemporal(true);
        Generation.SelectionChanged += (_, _) => UpdateTemporal(false);
        UpdateTemporal(true);
        var args = Environment.GetCommandLineArgs();
        if (args.Length == 3 && args[1] == "--screenshot")
        {
            // Render just our client area before enumerating other window titles.
            ContentRendered += (_, _) =>
            {
                try
                {
                    // Exercise mutual exclusion before rendering the release screenshot.
                    SelectTemporal(this,new RoutedEventArgs());
                    if (ScaleMethod.SelectedIndex!=6 || Generation.SelectedIndex!=3 || Rates.IsEnabled || Triple.IsChecked==true)
                        throw new InvalidOperationException("RTX profile");
                    Generation.SelectedIndex=1;
                    if (ScaleMethod.SelectedIndex!=0 || !Rates.IsEnabled)
                        throw new InvalidOperationException("Frame generation mode");
                    SelectTemporal(this,new RoutedEventArgs());
                    UpdateLayout();
                    var area = (FrameworkElement)VisualTreeHelper.GetChild(this, 0);
                    var bitmap = new RenderTargetBitmap((int)area.ActualWidth, (int)area.ActualHeight, 96, 96, PixelFormats.Pbgra32);
                    bitmap.Render(area);
                    var encoder = new PngBitmapEncoder();
                    encoder.Frames.Add(BitmapFrame.Create(bitmap));
                    using var file = File.Create(args[2]);
                    encoder.Save(file);
                    Application.Current.Shutdown(0);
                }
                catch (Exception ex) { File.WriteAllText(args[2]+".log",ex.ToString()); Application.Current.Shutdown(1); }
            };
            return;
        }
        Loaded += RefreshWindows;
        Closed += (_, _) => StopViewer();
    }

    private void RefreshWindows(object sender, RoutedEventArgs e)
    {
        var old = Sources.SelectedItem as Source;
        while (Sources.Items.Count > 1) Sources.Items.RemoveAt(Sources.Items.Count - 1);
        Sources.SelectedIndex = 0;
        foreach (var proc in Process.GetProcesses())
        {
            using (proc)
            {
                try
                {
                    if (proc.Id == Environment.ProcessId || proc.Id == viewer?.Id) continue;
                    var handle = proc.MainWindowHandle;
                    var title = proc.MainWindowTitle;
                    if (handle == 0 || string.IsNullOrWhiteSpace(title)) continue;
                    var entry = new Source(title + "  ·  " + proc.ProcessName, handle, proc.Id);
                    Sources.Items.Add(entry);
                    if (old?.Handle == handle && old.Id == proc.Id) Sources.SelectedItem = entry;
                }
                catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception or NotSupportedException) {}
            }
        }
    }

    private void StopViewer()
    {
        try
        {
            if (viewer is { HasExited:false } child && !child.CloseMainWindow()) child.Kill();
        }
        catch (Exception ex) { SetStatus(ex.Message); }
    }

    private void OpenLossless(object sender,RoutedEventArgs e)
    {
        if (viewer != null) { SetStatus("Сначала остановите захват GreenTechUP."); return; }
        try
        {
            Process.Start(new ProcessStartInfo("steam://run/993090") { UseShellExecute = true });
            SetStatus("Выберите LS1 или LSFG в установленной Lossless Scaling.");
        }
        catch (Exception ex) { SetStatus("Steam недоступен. " + ex.Message); }
    }

    private async void CaptureClick(object sender, RoutedEventArgs e)
    {
        if (viewer != null) { StopViewer(); return; }
        if (Sources.SelectedItem is not Source source || source.Handle == 0)
        {
            SetStatus("Выберите окно игры. Если его нет в списке, нажмите «Обновить».");
            return;
        }
        if (Generation.SelectedIndex==3 || ScaleMethod.SelectedIndex==6)
        {
            CaptureButton.IsEnabled=false;
            try
            {
                if (!await EnsureTemporalAsync(ScaleMethod.SelectedIndex==6,Generation.SelectedIndex==3) || !IsVisible) return;
            }
            catch (Exception ex) { MessageBox.Show(this,ex.Message,"GreenTechUP"); SetStatus("Не удалось подготовить плагин."); return; }
            finally { CaptureButton.IsEnabled=true; }
        }
        var api = Vulkan.IsChecked == true ? "vulkan" : "direct3d12";
        var start = new ProcessStartInfo(Path.Combine(AppContext.BaseDirectory, "GreenTechUP-Capture.exe"))
        {
            UseShellExecute = false, CreateNoWindow = true, RedirectStandardError = true,
            StandardErrorEncoding = System.Text.Encoding.UTF8
        };
        start.ArgumentList.Add(source.Handle.ToString());
        start.ArgumentList.Add(source.Id.ToString());
        start.ArgumentList.Add(api);
        start.ArgumentList.Add(ScaleMethod.SelectedIndex.ToString());
        start.ArgumentList.Add(SyncFrames.IsChecked == true ? "1" : "0");
        start.ArgumentList.Add(FullScreen.IsChecked == true ? "1" : "0");
        start.ArgumentList.Add(Generation.SelectedIndex.ToString());
        start.ArgumentList.Add(Quad.IsChecked == true ? "4" : Triple.IsChecked == true ? "3" : "2");
        start.ArgumentList.Add(((int)Sharp.Value).ToString());
        try
        {
            using var child = Process.Start(start) ?? throw new IOException("Не удалось запустить вывод.");
            viewer = child;
            CaptureButton.Content = "Остановить захват";
            CaptureButton.Tag = "\uE71A";
            SetStatus($"Вывод через {api}   ·   Изменения настроек применятся при следующем запуске.");
            var error = await child.StandardError.ReadToEndAsync();
            await child.WaitForExitAsync();
            if (child.ExitCode != 0)
                throw new IOException($"Ошибка {api} ({child.ExitCode}). Проверьте драйвер, окно и выбранный API.\n" + error);
            SetStatus("Захват остановлен.");
        }
        catch (Exception ex)
        {
            SetStatus("Не удалось вывести изображение.");
            if (IsVisible) MessageBox.Show(this, ex.Message, "GreenTechUP");
        }
        finally
        {
            viewer = null;
            CaptureButton.Content = "Начать захват";
            CaptureButton.Tag = "\uE768";
        }
    }
}
