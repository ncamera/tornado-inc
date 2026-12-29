using System;
using System.Diagnostics;
using System.IO;
using System.Windows.Forms;

[assembly: System.Reflection.AssemblyProduct("Tornado Inc QA v7")]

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
        bool direct = args.Length > 0 && (args[0] == "-CheckDirect" || args[0] == "-CheckDirectPreview");
        bool detour = args.Length > 0 && (args[0] == "-CheckDetour" || args[0] == "-CheckDetourPreview");
        bool circuit = args.Length > 0 && (args[0] == "-CheckCircuit" || args[0] == "-CheckCircuitPreview");
        bool test = (args.Length == 2 || args.Length == 3) &&
            (args[0] == "-Check" || args[0] == "-CheckAudio" || args[0] == "-CheckResume" ||
             args[0] == "-CheckPhysics" || args[0] == "-ComparePhysics" || args[0] == "-CheckFootage" ||
             args[0] == "-CheckDivide" || args[0] == "-CompareDivide" || direct || detour || circuit);
        if (!test && args.Length > 0 && (args[0].StartsWith("-Check", StringComparison.OrdinalIgnoreCase) ||
            args[0].StartsWith("-Compare", StringComparison.OrdinalIgnoreCase)))
            return 2;
        if (test) profile = Path.GetFullPath(args[1]);
        string options = "-UserDir=\"" + profile + "\" -NoSplash";
        if (test)
        {
            string size = args.Length == 3 ? args[2] : "1280x720";
            if (size != "1280x720" && size != "1920x1080" && size != "2560x1080" && size != "3840x2160")
                return 2;
            if (args[0] == "-CompareDivide" && size != "1920x1080" && size != "3840x2160") return 2;
            if ((direct || detour || circuit) && size != "1280x720") return 2;
            options += " -StormCheck -windowed -ResX=" + size.Split('x')[0] + " -ResY=" + size.Split('x')[1] +
                       " -unattended -RenderOffscreen -NoScreenMessages";
            options += args[0] == "-CheckAudio" ? " -StormAudioCheck" : " -NoSound";
            if (args[0] == "-CheckDivide") options += " -StormDivideCheck";
            if (args[0] == "-CompareDivide") options += " -StormDivideBenchmark";
            if (circuit) options += " -StormCircuit";
            if (args[0] == "-CheckFootage" || direct || detour || circuit) options += " -StormFootage";
            if (direct) options += " -StormDirect";
            if (detour) options += " -StormDetour";
            if (args[0] == "-CheckDirectPreview" || args[0] == "-CheckDetourPreview" || args[0] == "-CheckCircuitPreview") options += " -StormPreview";
            if (args[0] == "-CheckResume") options += " -StormResumeCheck";
            if (args[0] == "-CheckPhysics" || args[0] == "-ComparePhysics") options += " -StormPhysicsCheck";
            if (args[0] == "-ComparePhysics") options += " -StormCompare";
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
