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
        if (s.TryGetProperty("mission", out var mission))
        {
            Console.WriteLine($"\u001b[96mMissao (Dia {mission.GetProperty("day")}) {mission.GetProperty("completed")}/8: " +
                $"{mission.GetProperty("title").GetString()} — {mission.GetProperty("objective").GetString()} " +
                $"[{mission.GetProperty("progress")}/{mission.GetProperty("target")}]\u001b[0m");
        }
        Console.WriteLine($"Obsessão  {Bar(s.GetProperty("obsession").GetInt32(), "95")}");
        Console.WriteLine($"Suspeita  {Bar(s.GetProperty("suspicion").GetInt32(), "93")}");
        Console.WriteLine($"Sanidade  {Bar(s.GetProperty("sanity").GetInt32(), "96")}");
        Console.WriteLine($"\n{s.GetProperty("message").GetString()}");
        Console.WriteLine("\nWASD mover | E interagir/esconder | Q dash | P/F2 screenshot | H ajuda | Espaco pausa | R reiniciar | Esc sair");
        Console.WriteLine("Y=Yuna  R=Ren  r=rivais  T=professora  H=coração  L=armário  S=sakura");
    }

    private static void ShowHelp()
    {
        Console.Clear();
        Console.WriteLine("YANDERE DEMONIA v0.4.0 — AJUDA");
        Console.WriteLine("Objetivo: cumpra as 8 missoes dos Dias 1-3 (painel na tela).");
        Console.WriteLine("Colete coracoes, observe o Ren, espante rivais, esconda-se,");
        Console.WriteLine("entregue um presente e confesse sob a sakura com E.");
        Console.WriteLine("Fuja da Professora Kaede; esconda-se num armario (L) com E.");
        Console.WriteLine("Espante rivais com E de perto. Q = dash na ultima direcao.");
        Console.WriteLine("P ou F2 salva screenshot em art/ ao lado do executavel.");
        Console.WriteLine("R reinicia, Espaco pausa, Esc sai. Pressione qualquer tecla...");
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
            Console.WriteLine("Yandere Demonia v0.4.0");
            Console.WriteLine("Uso: YandereDemonia [--demo] [--render caminho.ppm]");
            Console.WriteLine("Sem argumentos: joga no terminal (WASD/E/Q, H ajuda).");
            return 0;
        }
        IntPtr game;
        try { game = Native.yd_create(); }
        catch (DllNotFoundException)
        {
            Console.WriteLine("Erro: yandere_core.dll nao encontrada.");
            Console.WriteLine("Mantenha yandere_core.dll na mesma pasta do YandereDemonia.exe.");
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
                Console.WriteLine(ok == 1 ? $"Screenshot renderizado pelo C++: {path}" : "Falha ao renderizar screenshot.");
                return ok == 1 ? 0 : 1;
            }
            if (Console.IsInputRedirected)
            {
                Console.WriteLine("Este jogo precisa de um terminal interativo. Use --help.");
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
                    Console.WriteLine(status == "won"
                        ? "\nFINAL BOM: Ren aceitou a demonia. R = jogar de novo, Esc = sair."
                        : "\nFIM DE JOGO. R = tentar de novo, Esc = sair.");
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
                    Console.WriteLine("\nPAUSADO. Pressione qualquer tecla para continuar...");
                    Console.ReadKey(true);
                    continue;
                }
                if (key == ConsoleKey.R)
                {
                    Native.yd_destroy(game);
                    game = Native.yd_create();
                    notice = "Jogo reiniciado.";
                    continue;
                }
                if (key == ConsoleKey.P || key == ConsoleKey.F2)
                {
                    string shot = SaveScreenshot(game);
                    notice = shot.Length > 0 ? $"Screenshot salvo: {shot}" : "Falha ao salvar screenshot.";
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
