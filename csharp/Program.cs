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
        Console.WriteLine("║  YANDERE DEMÔNIA — Academia Sakura        ║");
        Console.WriteLine("║  Yuna (21) caça corações por Ren (22)     ║");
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
                    'L' => "\u001b[33mL\u001b[0m",
                    '#' => "\u001b[90m#\u001b[0m",
                    _ => ch.ToString()
                });
            }
            Console.WriteLine();
        }
        Console.WriteLine($"Corações: {s.GetProperty("hearts")}/5   Turno: {s.GetProperty("tick")}");
        Console.WriteLine($"Obsessão  {Bar(s.GetProperty("obsession").GetInt32(), "95")}");
        Console.WriteLine($"Suspeita  {Bar(s.GetProperty("suspicion").GetInt32(), "93")}");
        Console.WriteLine($"Sanidade  {Bar(s.GetProperty("sanity").GetInt32(), "96")}");
        Console.WriteLine($"\n{s.GetProperty("message").GetString()}");
        Console.WriteLine("\nWASD mover | E interagir/esconder | Q dash | P screenshot | Esc sair");
        Console.WriteLine("Y=Yuna  R=Ren  r=rivais  T=professora  H=coração  L=armário  S=sakura");
    }

    private static int Main(string[] args)
    {
        IntPtr game = Native.yd_create();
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
                Console.WriteLine(ok == 1 ? $"Screenshot renderizado pelo C++: {path}" : "Falha ao renderizar screenshot.");
                return ok == 1 ? 0 : 1;
            }

            while (true)
            {
                Draw(game);
                using var doc = JsonDocument.Parse(Native.State(game));
                if (doc.RootElement.GetProperty("status").GetString() != "playing")
                {
                    Console.WriteLine("\nFIM DE JOGO. Pressione qualquer tecla.");
                    Console.ReadKey(true);
                    break;
                }
                var key = Console.ReadKey(true).Key;
                if (key == ConsoleKey.Escape) break;
                if (key == ConsoleKey.P)
                {
                    Directory.CreateDirectory("art");
                    Native.yd_render_ppm(game, "art/screenshot.ppm");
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
                    _ => '\0'
                };
                if (input != '\0') Native.yd_step(game, (byte)input);
            }
            return 0;
        }
        finally { Native.yd_destroy(game); }
    }
}
