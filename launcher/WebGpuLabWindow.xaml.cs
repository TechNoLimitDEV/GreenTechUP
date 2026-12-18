using Microsoft.Web.WebView2.Core;
using System.IO;
using System.Windows;

namespace GreenTechUP.Launcher;

public partial class WebGpuLabWindow : Window
{
    public WebGpuLabWindow()
    {
        InitializeComponent();
    }

    private async void Window_Loaded(object sender, RoutedEventArgs e)
    {
        try
        {
            var webGpuDirectory = Path.Combine(AppContext.BaseDirectory, "webgpu");
            var pagePath = Path.Combine(webGpuDirectory, "index.html");
            if (!File.Exists(pagePath))
            {
                StatusText.Text = "WebGPU page assets are missing. Repair or reinstall GreenTechUP.";
                return;
            }

            var userDataDirectory = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "GreenTechUP",
                "WebView2");

            Directory.CreateDirectory(userDataDirectory);
            var environment = await CoreWebView2Environment.CreateAsync(
                browserExecutableFolder: null,
                userDataFolder: userDataDirectory,
                options: null);

            await WebGpuView.EnsureCoreWebView2Async(environment);

            WebGpuView.CoreWebView2.Settings.AreDevToolsEnabled = false;
            WebGpuView.CoreWebView2.Settings.AreDefaultContextMenusEnabled = false;
            WebGpuView.CoreWebView2.Settings.IsStatusBarEnabled = false;
            WebGpuView.CoreWebView2.Settings.IsZoomControlEnabled = false;

            WebGpuView.CoreWebView2.WebMessageReceived += (_, args) =>
            {
                StatusText.Text = args.TryGetWebMessageAsString();
            };

            WebGpuView.CoreWebView2.NavigationCompleted += (_, args) =>
            {
                if (!args.IsSuccess)
                    StatusText.Text = $"WebGPU page navigation failed: {args.WebErrorStatus}";
            };

            WebGpuView.CoreWebView2.SetVirtualHostNameToFolderMapping(
                "greentechup.local",
                webGpuDirectory,
                CoreWebView2HostResourceAccessKind.DenyCors);

            WebGpuView.CoreWebView2.Navigate("https://greentechup.local/index.html");
            StatusText.Text = "WebGPU lab page loaded. Waiting for adapter and device initialization…";
        }
        catch (WebView2RuntimeNotFoundException)
        {
            StatusText.Text = "Microsoft Edge WebView2 Runtime is missing. Install the Evergreen Runtime from Microsoft's official WebView2 page.";
        }
        catch (Exception ex)
        {
            StatusText.Text = $"WebGPU lab initialization failed: {ex.Message}";
        }
    }
}
