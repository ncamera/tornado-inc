using System;
using System.Diagnostics;
using System.IO;
using System.Windows.Forms;

// A Shipping build normally shares local settings across all versions.
// Give every package a private profile before launching the engine.
static class CheckpointLauncher
{
    [STAThread]
    static int Main(string[] args)
    {
        string root = AppDomain.CurrentDomain.BaseDirectory;
        string game = Path.Combine(root, @"TornadoInc\Binaries\Win64\TornadoInc-Win64-Shipping.exe");
        string profile = Path.Combine(root, "Player");
        bool test = args.Length == 2 && (args[0] == "-Check" || args[0] == "-CheckAudio");
        if (test) profile = Path.GetFullPath(args[1]);
        string options = "-UserDir=\"" + profile + "\" -NoSplash";
        if (test)
        {
            options += " -StormCheck -windowed -ResX=1280 -ResY=720 -unattended -RenderOffscreen -NoScreenMessages";
            if (args[0] == "-Check") options += " -NoSound";
        }
        try
        {
            Directory.CreateDirectory(profile);
            var start = new ProcessStartInfo(game, options);
            start.UseShellExecute = false;
            start.WorkingDirectory = Path.GetDirectoryName(game);
            if (test) start.WindowStyle = ProcessWindowStyle.Hidden;
            using (Process process = Process.Start(start))
            {
                process.WaitForExit();
                return process.ExitCode;
            }
        }
        catch (Exception failure)
        {
            if (!test) MessageBox.Show(failure.Message, "Tornado Inc", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 1;
        }
    }
}
