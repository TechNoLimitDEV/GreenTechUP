using Microsoft.Win32;
using System.Diagnostics;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Interop;
using System.Windows.Threading;
using System.Runtime.InteropServices;

namespace GreenTechUP.Launcher;

public partial class MainWindow
{
    private GraphicsWindow? graphics;
    private readonly DispatcherTimer graphicsTimer = new() { Interval = TimeSpan.FromMilliseconds(40) };
    private bool keyDown;

    [DllImport("user32.dll")]
    private static extern short GetAsyncKeyState(int key);
    [DllImport("user32.dll")]
    private static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")]
    private static extern uint GetWindowThreadProcessId(IntPtr window, out uint pid);

    private void StartGraphicsMenu()
    {
        graphicsTimer.Tick += (_, _) =>
        {
            // F12 is reserved for debugging by RegisterHotKey. Observe only its down edge.
            bool down = GetAsyncKeyState(0x7B) < 0;
            bool pressed = down && !keyDown;
            keyDown = down;
            if (!pressed) return;
            var foreground = GetForegroundWindow();
            if (foreground == IntPtr.Zero) return;
            if (foreground == new WindowInteropHelper(this).Handle ||
                (graphics != null && foreground == new WindowInteropHelper(graphics).Handle))
            {
                ToggleGraphics();
                return;
            }
            if (string.IsNullOrEmpty(selectedExecutable)) return;
            GetWindowThreadProcessId(foreground, out var pid);
            try
            {
                using var process = Process.GetProcessById((int)pid);
                if (string.Equals(process.MainModule?.FileName, selectedExecutable, StringComparison.OrdinalIgnoreCase))
                    ToggleGraphics();
            }
            catch (Exception ex) when (ex is ArgumentException or InvalidOperationException or System.ComponentModel.Win32Exception or NotSupportedException)
            {
                SetStatus("F12: cannot identify the game. Open graphics from the launcher.");
            }
        };
        graphicsTimer.Start();
        Closed += (_, _) => { graphicsTimer.Stop(); graphics?.Close(); };
    }

    private void Graphics_Click(object sender, RoutedEventArgs e) => ToggleGraphics();

    private void ToggleGraphics()
    {
        if (graphics == null)
        {
            graphics = new GraphicsWindow();
            graphics.Closed += (_, _) => graphics = null;
        }
        if (graphics.IsVisible) graphics.Hide();
        else { graphics.Show(); graphics.Activate(); }
    }
}

public partial class GraphicsWindow : Window
{
    private GraphicsIni? document;
    private readonly List<TextBox> inputs = new();

    public GraphicsWindow()
    {
        InitializeComponent();
        PreviewKeyDown += (_, e) => { if (e.Key == Key.Escape) Hide(); };
    }

    private void OpenFile(object sender, RoutedEventArgs e)
    {
        var dialog = new OpenFileDialog { Filter = "INI (*.ini)|*.ini" };
        if (dialog.ShowDialog(this) != true) return;
        try { LoadFile(dialog.FileName); }
        catch (Exception ex) { MessageBox.Show(this, ex.Message, "GreenTechUP"); }
    }

    private void LoadFile(string path)
    {
        document = new GraphicsIni(path);
        LocationText.Text = path;
        Rows.Children.Clear();
        inputs.Clear();
        foreach (var field in document.Fields)
        {
            var row = new DockPanel { Margin = new Thickness(0, 5, 8, 5) };
            var input = new TextBox { Text = field.Original, Width = 104, Padding = new Thickness(7) };
            DockPanel.SetDock(input, Dock.Right);
            row.Children.Add(input);
            row.Children.Add(new TextBlock { Text = field.Label, TextWrapping = TextWrapping.Wrap,
                VerticalAlignment = VerticalAlignment.Center });
            inputs.Add(input);
            Rows.Children.Add(row);
        }
        SaveButton.IsEnabled = true;
    }

    private void SaveFile(object sender, RoutedEventArgs e)
    {
        if (document == null) return;
        try
        {
            var backup = document.Save(inputs.Select(input => input.Text).ToArray());
            SaveButton.IsEnabled = false;
            MessageBox.Show(this, "Настройки записаны. Резервная копия\n" + backup, "GreenTechUP");
            LoadFile(LocationText.Text);
        }
        catch (Exception ex) { MessageBox.Show(this, ex.Message, "GreenTechUP"); }
    }
}
