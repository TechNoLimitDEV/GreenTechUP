using Microsoft.Win32;
using System.Diagnostics;
using System.IO;
using System.Net;
using System.Net.Http;
using System.Security.Cryptography;
using System.Text;
using System.Windows;

namespace GreenTechUP.Launcher;

public partial class MainWindow : Window
{
    private const string MfgArchiveUrl =
        "https://github.com/dashdogy/MFG-Unlocker/releases/download/v1.7.3/MFGUnlocker-v1.7.3.zip";
    private const string MfgReleaseUrl =
        "https://github.com/dashdogy/MFG-Unlocker/releases/tag/v1.7.3";
    private const string MfgInstallGuideUrl =
        "https://github.com/dashdogy/MFG-Unlocker/blob/main/docs/install.md";
    private const string MfgArchiveSha256 =
        "004A22747FD00AA0EA906B5D9A6F2F7EF35578631B7F3849DA73CBA811CD1222";

    private static readonly HttpClient Http = new(new HttpClientHandler
    {
        AutomaticDecompression = DecompressionMethods.All
    });

    private string? selectedExecutable;
    private string? lastArchitecture;

    public MainWindow()
    {
        InitializeComponent();
        StartGraphicsMenu();
        InitializeCapture();
        AppendReport("GreenTechUP 0.6.0 desktop launcher initialized.");
        AppendReport("Compatibility scans are read-only. INI edits require explicit Save in the F12 menu.");
        AppendReport("WebGPU Renderer Lab uses a separate test surface; it is not the game's renderer.");
        AppendReport("D3D9On12 probe creates a private hidden test device; it does not attach to GreenTech.");
    }

    private void Browse_Click(object sender, RoutedEventArgs e)
    {
        var dialog = new OpenFileDialog
        {
            Title = "Select GreenTech executable",
            Filter = "Windows executable (*.exe)|*.exe|All files (*.*)|*.*",
            CheckFileExists = true,
            Multiselect = false
        };

        if (dialog.ShowDialog(this) == true)
        {
            SetTarget(dialog.FileName);
            SetStatus("Executable selected. Run Analyze compatibility.");
        }
    }

    private void Detect_Click(object sender, RoutedEventArgs e)
    {
        foreach (var process in Process.GetProcesses())
        {
            using (process)
            {
                var name = process.ProcessName;
                var looksLikeGame = name.Contains("greentech", StringComparison.OrdinalIgnoreCase)
                    || name.Contains("gta_sa", StringComparison.OrdinalIgnoreCase)
                    || name.Contains("crmp", StringComparison.OrdinalIgnoreCase);

                if (!looksLikeGame)
                    continue;

                try
                {
                    var path = process.MainModule?.FileName;
                    if (string.IsNullOrWhiteSpace(path) || !File.Exists(path))
                        continue;

                    SetTarget(path);
                    AppendReport($"Detected process: {name} (PID {process.Id})");
                    SetStatus($"Detected running process {name} (PID {process.Id}).");
                    return;
                }
                catch (Exception ex) when (ex is System.ComponentModel.Win32Exception
                                           or InvalidOperationException
                                           or NotSupportedException)
                {
                    // Another process may exit or have a different privilege level.
                }
            }
        }

        MessageBox.Show(this,
            "No running process with a GreenTech / GTA:SA / CRMP-like name was found.\nStart the game, or use Browse to select its EXE.",
            "GreenTechUP · Process detection",
            MessageBoxButton.OK,
            MessageBoxImage.Information);
        SetStatus("No matching running process found.");
    }

    private void Analyze_Click(object sender, RoutedEventArgs e)
    {
        var path = GetTargetPath();
        if (path is null)
            return;

        try
        {
            lastArchitecture = ReadPeArchitecture(path);
            var directory = Path.GetDirectoryName(path)!;
            var localFiles = Directory.EnumerateFiles(directory)
                .Select(Path.GetFileName)
                .Where(name => name is not null)
                .Cast<string>()
                .ToHashSet(StringComparer.OrdinalIgnoreCase);

            var loadedModules = TryReadLoadedModules(path);
            var allEvidence = new HashSet<string>(localFiles, StringComparer.OrdinalIgnoreCase);
            allEvidence.UnionWith(loadedModules);

            bool Has(string name) => allEvidence.Contains(name);
            bool hasStreamline = allEvidence.Any(name => name.StartsWith("sl.", StringComparison.OrdinalIgnoreCase));
            bool hasDlssFg = Has("sl.dlss_g.dll") || Has("nvngx_dlssg.dll");
            bool hasD3D12 = Has("d3d12.dll");
            bool hasD3D11 = Has("d3d11.dll");
            bool hasD3D9 = Has("d3d9.dll");

            var report = new StringBuilder();
            report.AppendLine("GREENTECHUP COMPATIBILITY REPORT");
            report.AppendLine(new string('=', 38));
            report.AppendLine($"Executable: {path}");
            report.AppendLine($"PE architecture: {lastArchitecture}");
            report.AppendLine();
            report.AppendLine("Graphics / NVIDIA evidence (file or loaded-module presence only):");
            report.AppendLine($"  d3d9.dll:         {YesNo(hasD3D9)}");
            report.AppendLine($"  d3d11.dll:        {YesNo(hasD3D11)}");
            report.AppendLine($"  d3d12.dll:        {YesNo(hasD3D12)}");
            report.AppendLine($"  Streamline sl.*:  {YesNo(hasStreamline)}");
            report.AppendLine($"  DLSS-G runtime:   {YesNo(hasDlssFg)}");
            report.AppendLine($"  Loaded modules enumerated: {(loadedModules.Count > 0 ? "yes" : "no / process not running")}");
            report.AppendLine();
            report.AppendLine("GRAPHICS INTEGRATION STATUS");
            report.AppendLine("---------------------------");
            report.AppendLine("  WebGPU: separate renderer lab only; not connected to the game swap chain.");
            report.AppendLine("  D3D9On12: run the dedicated private-device probe to test Windows mapping support.");
            report.AppendLine("  DLSS Frame Generation: NOT integrated into the GreenTech renderer.");
            report.AppendLine("  No game renderer replacement, proxy DLL, or FPS uplift is claimed.");
            report.AppendLine();
            report.AppendLine("UNIVERSAL MFG UNLOCKER 1.7.3");
            report.AppendLine("---------------------------");

            if (!string.Equals(lastArchitecture, "x64", StringComparison.OrdinalIgnoreCase))
            {
                report.AppendLine("NOT COMPATIBLE: the selected executable is not x64.");
                report.AppendLine("MFG Unlocker 1.7.3 is a Windows x64 DLL and cannot be loaded into an x86 process.");
                MfgStatusText.Text = "Unsupported target architecture · x64 required.";
                MfgStatusText.Foreground = System.Windows.Media.Brushes.Orange;
                MfgDetailsText.Text = "The selected GreenTech executable is not x64. The MFG DLL cannot load into this process.";
            }
            else if (!hasStreamline || !hasDlssFg)
            {
                report.AppendLine("NOT VERIFIED: no complete Streamline DLSS-G evidence was found.");
                report.AppendLine("MFG Unlocker cannot create a missing game-engine Streamline Frame Generation integration.");
                report.AppendLine("A DLL presence scan is indicative only; it does not prove the active renderer.");
                MfgStatusText.Text = "Required Streamline / DLSS-G integration not detected.";
                MfgStatusText.Foreground = System.Windows.Media.Brushes.Orange;
                MfgDetailsText.Text = "The game must already provide a working Streamline DLSS Frame Generation path. MFG Unlocker cannot add one to a legacy renderer.";
            }
            else
            {
                report.AppendLine("POSSIBLE PREREQUISITES FOUND — NOT A COMPATIBILITY CERTIFICATION.");
                report.AppendLine("Streamline / DLSS-G-related files were found, but active integration is not proven.");
                report.AppendLine("GreenTech / CRMP is not listed in the upstream MFG Unlocker compatibility table.");
                MfgStatusText.Text = "Some prerequisites found · game compatibility unverified.";
                MfgStatusText.Foreground = System.Windows.Media.Brushes.LightGreen;
                MfgDetailsText.Text = "Do not install into a protected multiplayer client. Confirm GreenTech operator permission and the exact runtime path first.";
            }

            report.AppendLine();
            report.AppendLine("Important upstream restrictions:");
            report.AppendLine("  • MFG Unlocker supports Windows x64 games only.");
            report.AppendLine("  • DLSS MFG requires an existing Streamline DLSS-G integration.");
            report.AppendLine("  • The upstream author does not support games with anti-cheat.");
            report.AppendLine("  • GreenTech / CRMP is not a confirmed entry in the upstream compatibility list.");
            report.AppendLine();
            report.AppendLine("GreenTechUP does not install proxy DLLs or modify game files.");

            ReportTextBox.Text = report.ToString();
            SetStatus("Read-only compatibility scan completed.");
        }
        catch (Exception ex)
        {
            MessageBox.Show(this, ex.Message, "Compatibility scan failed", MessageBoxButton.OK, MessageBoxImage.Error);
            SetStatus("Compatibility scan failed.");
        }
    }

    private async void DownloadMfg_Click(object sender, RoutedEventArgs e)
    {
        if (!string.IsNullOrWhiteSpace(selectedExecutable) && File.Exists(selectedExecutable))
        {
            try
            {
                var architecture = ReadPeArchitecture(selectedExecutable);
                if (!string.Equals(architecture, "x64", StringComparison.OrdinalIgnoreCase))
                {
                    var answer = MessageBox.Show(this,
                        "The selected GreenTech executable is not x64. MFG Unlocker 1.7.3 cannot be loaded into it.\n\nDownload the original archive anyway for reference?",
                        "MFG Unlocker · Architecture warning",
                        MessageBoxButton.YesNo,
                        MessageBoxImage.Warning);
                    if (answer != MessageBoxResult.Yes)
                        return;
                }
            }
            catch
            {
                // Download is still allowed; the archive is never installed automatically.
            }
        }

        DownloadMfgButton.IsEnabled = false;
        DownloadMfgButton.Content = "Downloading and verifying…";
        SetStatus("Downloading the original MFG Unlocker archive from the author's GitHub release.");

        try
        {
            using var response = await Http.GetAsync(MfgArchiveUrl, HttpCompletionOption.ResponseHeadersRead);
            response.EnsureSuccessStatusCode();
            var bytes = await response.Content.ReadAsByteArrayAsync();

            var actualHash = Convert.ToHexString(SHA256.HashData(bytes));
            if (!actualHash.Equals(MfgArchiveSha256, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("SHA-256 verification failed. The downloaded archive will not be kept.");

            var destinationDirectory = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "GreenTechUP", "downloads");
            Directory.CreateDirectory(destinationDirectory);

            var destination = Path.Combine(destinationDirectory, "MFGUnlocker-v1.7.3.zip");
            await File.WriteAllBytesAsync(destination, bytes);

            AppendReport("");
            AppendReport("MFG Unlocker v1.7.3: official archive downloaded and SHA-256 verified.");
            AppendReport($"SHA-256: {actualHash}");
            AppendReport($"Saved to: {destination}");
            AppendReport("The archive has NOT been installed into the game directory.");

            SetStatus("Original MFG Unlocker archive verified and saved. No game files were changed.");
            MessageBox.Show(this,
                "The original archive was downloaded and its SHA-256 checksum matches the official GitHub release.\n\nIt has been saved under LocalAppData\\GreenTechUP\\downloads and will now open in Windows Explorer.\n\nGreenTechUP does not copy or rename proxy DLLs into the multiplayer client.",
                "MFG Unlocker · Verified download",
                MessageBoxButton.OK,
                MessageBoxImage.Information);

            Process.Start(new ProcessStartInfo(destination) { UseShellExecute = true });
        }
        catch (Exception ex)
        {
            MessageBox.Show(this,
                $"The download or integrity check failed:\n{ex.Message}\n\nYou can open the author's release page and download it manually.",
                "MFG Unlocker download failed",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
            SetStatus("MFG Unlocker download failed; no file was installed.");
        }
        finally
        {
            DownloadMfgButton.IsEnabled = true;
            DownloadMfgButton.Content = "Download verified original v1.7.3";
        }
    }

    private void OpenWebGpuLab_Click(object sender, RoutedEventArgs e)
    {
        var window = new WebGpuLabWindow { Owner = this };
        window.Show();
    }

    private async void RunD3D9On12Probe_Click(object sender, RoutedEventArgs e)
    {
        var diagnosticsPath = Path.Combine(AppContext.BaseDirectory, "GreenTechUP-Diagnostics.exe");
        if (!File.Exists(diagnosticsPath))
        {
            MessageBox.Show(this,
                "GreenTechUP-Diagnostics.exe was not found beside the launcher. Repair or reinstall GreenTechUP.",
                "D3D9On12 probe", MessageBoxButton.OK, MessageBoxImage.Warning);
            return;
        }

        SetStatus("Running a private D3D9On12 test device. The game is not being accessed.");
        try
        {
            var startInfo = new ProcessStartInfo
            {
                FileName = diagnosticsPath,
                Arguments = "--d3d9on12-probe",
                WorkingDirectory = AppContext.BaseDirectory,
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                CreateNoWindow = true
            };

            using var process = Process.Start(startInfo);
            if (process is null)
                throw new InvalidOperationException("The diagnostics process could not be started.");

            var standardOutput = process.StandardOutput.ReadToEndAsync();
            var standardError = process.StandardError.ReadToEndAsync();
            await process.WaitForExitAsync();

            var output = await standardOutput;
            var error = await standardError;
            ReportTextBox.Text = string.IsNullOrWhiteSpace(error)
                ? output
                : output + Environment.NewLine + "ERRORS:" + Environment.NewLine + error;

            SetStatus(process.ExitCode == 0
                ? "D3D9On12 mapping probe completed. This does not certify GreenTech compatibility or FPS gains."
                : $"D3D9On12 probe returned exit code {process.ExitCode}.");
        }
        catch (Exception ex)
        {
            MessageBox.Show(this, ex.Message, "D3D9On12 probe failed", MessageBoxButton.OK, MessageBoxImage.Error);
            SetStatus("D3D9On12 probe failed.");
        }
    }

    private void Launch_Click(object sender, RoutedEventArgs e)
    {
        var path = GetTargetPath();
        if (path is null)
            return;

        try
        {
            Process.Start(new ProcessStartInfo(path)
            {
                WorkingDirectory = Path.GetDirectoryName(path)!,
                UseShellExecute = true
            });
            SetStatus("Started the selected executable. Use the official GreenTech launcher if required by the client.");
        }
        catch (Exception ex)
        {
            MessageBox.Show(this, ex.Message, "Could not start executable", MessageBoxButton.OK, MessageBoxImage.Error);
        }
    }

    private void OpenFolder_Click(object sender, RoutedEventArgs e)
    {
        var path = GetTargetPath();
        if (path is null)
            return;

        Process.Start(new ProcessStartInfo(Path.GetDirectoryName(path)!) { UseShellExecute = true });
    }

    private void OpenGuide_Click(object sender, RoutedEventArgs e) =>
        OpenUrl("https://github.com/TechNoLimitDEV/GreenTechUP/blob/main/docs/LAUNCHER_RU.md");

    private void OpenMfgGuide_Click(object sender, RoutedEventArgs e) =>
        OpenUrl(MfgInstallGuideUrl);

    private void OpenGreenTech_Click(object sender, RoutedEventArgs e) =>
        OpenUrl("https://greentech-rp.com/");

    private static void OpenUrl(string url) =>
        Process.Start(new ProcessStartInfo(url) { UseShellExecute = true });

    private string? GetTargetPath()
    {
        var path = GamePathTextBox.Text.Trim().Trim('"');
        if (string.IsNullOrWhiteSpace(path) || !File.Exists(path))
        {
            MessageBox.Show(this, "Select an existing Windows executable first.", "GreenTechUP", MessageBoxButton.OK, MessageBoxImage.Information);
            return null;
        }

        selectedExecutable = path;
        return path;
    }

    private void SetTarget(string path)
    {
        selectedExecutable = path;
        GamePathTextBox.Text = path;
        lastArchitecture = null;
    }

    private void SetStatus(string message) => StatusText.Text = message;

    private void AppendReport(string line)
    {
        if (string.IsNullOrWhiteSpace(ReportTextBox.Text))
            ReportTextBox.Text = line;
        else
            ReportTextBox.Text += Environment.NewLine + line;
    }

    private static string YesNo(bool value) => value ? "yes" : "no";

    private static string ReadPeArchitecture(string path)
    {
        using var stream = File.OpenRead(path);
        using var reader = new BinaryReader(stream);

        if (reader.ReadUInt16() != 0x5A4D)
            throw new InvalidDataException("The selected file is not a valid PE executable (missing MZ header).");

        stream.Position = 0x3C;
        var peOffset = reader.ReadInt32();
        if (peOffset < 0 || peOffset > stream.Length - 6)
            throw new InvalidDataException("Invalid PE header offset.");

        stream.Position = peOffset;
        if (reader.ReadUInt32() != 0x00004550)
            throw new InvalidDataException("The selected file has no valid PE signature.");

        return reader.ReadUInt16() switch
        {
            0x014c => "x86",
            0x8664 => "x64",
            0xAA64 => "ARM64",
            var machine => $"unknown (0x{machine:X4})"
        };
    }

    private static HashSet<string> TryReadLoadedModules(string executablePath)
    {
        var result = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var executableName = Path.GetFileNameWithoutExtension(executablePath);

        foreach (var process in Process.GetProcessesByName(executableName))
        {
            using (process)
            {
                try
                {
                    foreach (ProcessModule module in process.Modules)
                        result.Add(module.ModuleName);
                }
                catch (Exception ex) when (ex is System.ComponentModel.Win32Exception
                                           or InvalidOperationException
                                           or NotSupportedException)
                {
                    // Module enumeration is best-effort and may require matching privileges/bitness.
                }
            }
        }

        return result;
    }
}
