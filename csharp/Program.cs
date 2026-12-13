using System.Runtime.InteropServices;
using System.Text.Json;

internal static class Native
{
    private const string Lib = "yandere_core";
    [DllImport(Lib)] public static extern IntPtr yd_create();
    [DllImport(Lib)] public static extern void yd_destroy(IntPtr game);
    [DllImport(Lib)] public static extern void yd_step(IntPtr game, byte input);
    [DllImport(Lib)] private static extern IntPtr yd_state_json(IntPtr game);
    [DllImport(Lib)] private static extern IntPtr yd_map_text(IntPtr game);
    [DllImport(Lib)] public static extern int yd_render_ppm(IntPtr game, string path);
    public static string State(IntPtr game) => Marshal.PtrToStringUTF8(yd_state_json(game)) ?? "{}";
    public static string Map(IntPtr game) => Marshal.PtrToStringUTF8(yd_map_text(game)) ?? "";
}

internal static class Program
{
    private static string Bar(int value, string color)
    {
        int filled = Math.Clamp(value, 0, 100) / 5;
        return $"\u001b[{color}m{new string('█', filled)}\u001b[90m{new string('░', 20 - filled)}\u001b[0m {value}%";
    }

    private static void Draw(IntPtr game)
    {
        using var doc = JsonDocument.Parse(Native.State(game));
        var s = doc.RootElement;
        Console.Clear();
        Console.WriteLine("\u001b[95m╔════════════════════════════════════════════╗");
        Console.WriteLine("║  OBSESSIVE HEART: Sakura Academy          ║");
        Console.WriteLine("║  Yuna (21) hunts hearts for Ren (22)      ║");
        Console.WriteLine("╚════════════════════════════════════════════╝\u001b[0m");
        foreach (var line in Native.Map(game).Split('\n'))
        {
            foreach (char ch in line)
            {
                Console.Write(ch switch
                {
                    'Y' => "\u001b[95mY\u001b[0m",
                    'R' => "\u001b[96mR\u001b[0m",
                    'H' => "\u001b[91m♥\u001b[0m",
                    'T' => "\u001b[93mT\u001b[0m",
                    'r' => "\u001b[94mr\u001b[0m",
                    'S' => "\u001b[95mS\u001b[0m",
                    'K' or 'P' or 'A' or 'G' or 'C' or 'M' => $"\u001b[93m{ch}\u001b[0m",
                    'L' => "\u001b[33mL\u001b[0m",
                    '#' => "\u001b[90m#\u001b[0m",
                    _ => ch.ToString()
                });
            }
            Console.WriteLine();
        }
        Console.WriteLine($"Hearts: {s.GetProperty("hearts")}/5   Turn: {s.GetProperty("tick")}");
        if (s.TryGetProperty("mission", out var mission))
        {
            Console.WriteLine($"\u001b[96mMission (Day {mission.GetProperty("day")}) {mission.GetProperty("completed")}/8: " +
                $"{mission.GetProperty("title").GetString()} — {mission.GetProperty("objective").GetString()} " +
                $"[{mission.GetProperty("progress")}/{mission.GetProperty("target")}]\u001b[0m");
        }
        Console.WriteLine($"Obsession {Bar(s.GetProperty("obsession").GetInt32(), "95")}");
        Console.WriteLine($"Suspicion {Bar(s.GetProperty("suspicion").GetInt32(), "93")}");
        Console.WriteLine($"Sanity    {Bar(s.GetProperty("sanity").GetInt32(), "96")}");
        if (s.TryGetProperty("brutality", out var brut))
        {
            int value = brut.GetProperty("value").GetInt32();
            string band = brut.GetProperty("band").GetString() ?? "";
            string color = value >= 80 ? "91" : value >= 60 ? "31" : value >= 40 ? "35" : "95";
            Console.WriteLine($"Brutality {Bar(value, color)} [{band}]" +
                (value >= 60 ? "  (fear aura + paranoia)" : value < 20 ? "  (flirt risk: high)" : ""));
        }
        if (s.TryGetProperty("inner_voice", out var inner))
            Console.WriteLine($"\u001b[90mYuna thinks: {inner.GetString()}\u001b[0m");
        if (s.TryGetProperty("inventory", out var inventory))
        {
            var slots = new List<string>();
            foreach (var item in inventory.EnumerateArray())
            {
                string state = item.GetProperty("used").GetBoolean() ? "used"
                    : item.GetProperty("owned").GetBoolean() ? "ready" : "not found";
                slots.Add($"[{item.GetProperty("slot")}] {item.GetProperty("name").GetString()} ({state})");
            }
            Console.WriteLine("Backpack: " + string.Join("  ", slots));
        }
        if (s.TryGetProperty("relationships", out var rels))
        {
            var parts = new List<string>
            {
                $"Ren {rels.GetProperty("ren").GetInt32():+#;-#;0}",
                $"Kaede {rels.GetProperty("teacher").GetInt32():+#;-#;0}"
            };
            foreach (var rival in rels.GetProperty("rivals").EnumerateArray())
            {
                string state = rival.GetProperty("eliminated").GetBoolean() ? "gone"
                    : rival.GetProperty("scared").GetBoolean() ? "fled"
                    : rival.GetProperty("value").GetInt32().ToString("+#;-#;0");
                parts.Add($"{rival.GetProperty("name").GetString()} {state}");
            }
            Console.WriteLine("Relationships: " + string.Join("  ", parts));
        }
        Console.WriteLine($"\n{s.GetProperty("message").GetString()}");
        if (s.TryGetProperty("dialogue", out var dialogue) &&
            dialogue.GetProperty("active").GetBoolean())
        {
            Console.WriteLine($"\u001b[95m{dialogue.GetProperty("speaker").GetString()}: " +
                $"\"{dialogue.GetProperty("line").GetString()}\"\u001b[0m");
            foreach (var choice in dialogue.GetProperty("choices").EnumerateArray())
                Console.WriteLine($"  [{choice.GetProperty("index")}] {choice.GetProperty("text").GetString()}");
            Console.WriteLine("Press 1-4 to answer.");
        }
        Console.WriteLine("\nWASD move | E interact/hide | Q dash | X banish rival | 1-6 use item | P/F2 screenshot | H help | Space pause | R restart | Esc quit");
        Console.WriteLine("Y=Yuna R=Ren r=rivals T=teacher H=heart L=locker S=sakura K=key P=potion A=letter G=gift C=camera M=amulet");
    }

    private static void ShowHelp()
    {
        Console.Clear();
        Console.WriteLine("OBSESSIVE HEART: SAKURA ACADEMY v0.6.0 - HELP");
        Console.WriteLine("Goal: complete the 8 missions of Days 1-3 (panel on screen).");
        Console.WriteLine("Collect hearts, watch Ren, deal with rivals, hide,");
        Console.WriteLine("give him a gift and confess under the sakura with E.");
        Console.WriteLine("Run from Teacher Kaede; hide in a locker (L) with E.");
        Console.WriteLine("Backpack (keys 1-6): Locker Key, Sleep Potion, Anonymous");
        Console.WriteLine("Letter, Gift for Ren, Camera, Demon Amulet. Pick items up");
        Console.WriteLine("by walking over them; consumables are spent on use.");
        Console.WriteLine("Rivals: scare with E, banish with X, sleep potion, or get");
        Console.WriteLine("them expelled with the anonymous letter. If Teacher Kaede");
        Console.WriteLine("witnesses it, suspicion spikes.");
        Console.WriteLine("Relationships (-100..100) react to your actions; the");
        Console.WriteLine("confession needs Ren at 50+, 90+ is the special ending.");
        Console.WriteLine("Brutality (Sweet/Jealous/Obsessive/Paranoid/Psychopath)");
        Console.WriteLine("rises when you scare, banish or threaten, and falls with");
        Console.WriteLine("kind acts. High brutality: rivals flee from your fear");
        Console.WriteLine("aura, paranoia triggers (did someone touch his wallet?!),");
        Console.WriteLine("the tone turns dark and elimination gets easier, but Ren");
        Console.WriteLine("gains less. Low brutality: other girls flirt with Ren");
        Console.WriteLine("more often, but Yuna stays calm with social bonuses.");
        Console.WriteLine("Dialogues: 19 scripted scenes with Ren, the rivals,");
        Console.WriteLine("Teacher Kaede and Yuna herself. Talk with E (hide in");
        Console.WriteLine("a locker for her inner-voice scenes) and answer 1-4;");
        Console.WriteLine("every answer moves relationships, brutality and sanity.");
        Console.WriteLine("Q = dash in the last direction. P/F2 saves a screenshot");
        Console.WriteLine("in art/ next to the executable.");
        Console.WriteLine("R restarts, Space pauses, Esc quits. Press any key...");
        Console.ReadKey(true);
    }

    private static string SaveScreenshot(IntPtr game)
    {
        string dir = Path.Combine(AppContext.BaseDirectory, "art");
        Directory.CreateDirectory(dir);
        string path = Path.Combine(dir, $"screenshot-{DateTime.Now:yyyyMMdd-HHmmss}.ppm");
        return Native.yd_render_ppm(game, path) == 1 ? path : "";
    }

    private static int Main(string[] args)
    {
        if (args.Contains("--help") || args.Contains("-h"))
        {
            Console.WriteLine("Obsessive Heart: Sakura Academy v0.6.0");
            Console.WriteLine("Usage: YandereDemonia [--demo] [--render path.ppm]");
            Console.WriteLine("No arguments: play in the terminal (WASD/E/Q/X/1-6, H help).");
            return 0;
        }
        IntPtr game;
        try { game = Native.yd_create(); }
        catch (DllNotFoundException)
        {
            Console.WriteLine("Error: the yandere_core native library was not found.");
            Console.WriteLine("Keep yandere_core.dll (Windows) / libyandere_core.so (Linux)");
            Console.WriteLine("in the same folder as the game executable.");
            return 2;
        }
        try
        {
            if (args.Contains("--demo") || args.Contains("--render"))
            {
                if (args.Contains("--demo"))
                    foreach (char move in "ddddwwwwdddd") Native.yd_step(game, (byte)move);
                string path = args.SkipWhile(a => a != "--render").Skip(1).FirstOrDefault() ?? "art/screenshot.ppm";
                Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(path))!);
                int ok = Native.yd_render_ppm(game, path);
                Console.WriteLine(Native.State(game));
                Console.WriteLine(ok == 1 ? $"Screenshot rendered by C++: {path}" : "Failed to render screenshot.");
                return ok == 1 ? 0 : 1;
            }
            if (Console.IsInputRedirected)
            {
                Console.WriteLine("This game needs an interactive terminal. Use --help.");
                return 2;
            }

            string? notice = null;
            while (true)
            {
                Draw(game);
                if (notice != null) { Console.WriteLine(notice); notice = null; }
                using var doc = JsonDocument.Parse(Native.State(game));
                string status = doc.RootElement.GetProperty("status").GetString() ?? "playing";
                if (status != "playing")
                {
                    string endingName = doc.RootElement.TryGetProperty("ending", out var ending)
                        ? ending.GetString() ?? "" : "";
                    Console.WriteLine(status == "won"
                        ? (endingName == "dark_confession"
                            ? "\nDARK ENDING: Ren is hers - and the whole academy is afraid. R = play again, Esc = quit."
                            : endingName == "special_confession"
                            ? "\nSPECIAL ENDING: Ren knew everything - and loves her anyway. R = play again, Esc = quit."
                            : endingName == "sweet_confession"
                            ? "\nSWEET ENDING: love, won gently, under the sakura. R = play again, Esc = quit."
                            : "\nGOOD ENDING: Ren accepted the demon girl. R = play again, Esc = quit.")
                        : "\nGAME OVER. R = try again, Esc = quit.");
                    var endKey = Console.ReadKey(true).Key;
                    if (endKey == ConsoleKey.R)
                    {
                        Native.yd_destroy(game);
                        game = Native.yd_create();
                        continue;
                    }
                    break;
                }
                var key = Console.ReadKey(true).Key;
                if (key == ConsoleKey.Escape) break;
                if (key == ConsoleKey.H || key == ConsoleKey.F1) { ShowHelp(); continue; }
                if (key == ConsoleKey.Spacebar)
                {
                    Console.WriteLine("\nPAUSED. Press any key to continue...");
                    Console.ReadKey(true);
                    continue;
                }
                if (key == ConsoleKey.R)
                {
                    Native.yd_destroy(game);
                    game = Native.yd_create();
                    notice = "Game restarted.";
                    continue;
                }
                if (key == ConsoleKey.P || key == ConsoleKey.F2)
                {
                    string shot = SaveScreenshot(game);
                    notice = shot.Length > 0 ? $"Screenshot saved: {shot}" : "Failed to save screenshot.";
                    continue;
                }
                char input = key switch
                {
                    ConsoleKey.W or ConsoleKey.UpArrow => 'w',
                    ConsoleKey.S or ConsoleKey.DownArrow => 's',
                    ConsoleKey.A or ConsoleKey.LeftArrow => 'a',
                    ConsoleKey.D or ConsoleKey.RightArrow => 'd',
                    ConsoleKey.E => 'e',
                    ConsoleKey.Q => 'q',
                    ConsoleKey.X => 'x',
                    ConsoleKey.D1 or ConsoleKey.NumPad1 => '1',
                    ConsoleKey.D2 or ConsoleKey.NumPad2 => '2',
                    ConsoleKey.D3 or ConsoleKey.NumPad3 => '3',
                    ConsoleKey.D4 or ConsoleKey.NumPad4 => '4',
                    ConsoleKey.D5 or ConsoleKey.NumPad5 => '5',
                    ConsoleKey.D6 or ConsoleKey.NumPad6 => '6',
                    _ => '\0'
                };
                if (input != '\0') Native.yd_step(game, (byte)input);
            }
            return 0;
        }
        finally { Native.yd_destroy(game); }
    }
}
