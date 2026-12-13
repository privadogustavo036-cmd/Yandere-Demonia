# Downloads — Yandere Demônia v0.4.0

## Windows (.exe)

**Arquivo:** `YandereDemonia-Windows.zip` (~35 MB)

1. Baixe e extraia o ZIP em qualquer pasta.
2. Abra a pasta `YandereDemonia` e dê dois cliques em **`YandereDemonia.exe`**.
3. Não precisa instalar .NET — o build é self-contained. Mantenha
   `yandere_core.dll` (núcleo C++ do jogo) na mesma pasta do `.exe`.
4. Se o SmartScreen reclamar de "editor desconhecido", clique em
   **Mais informações → Executar assim mesmo** (sem assinatura digital paga).

Controles: WASD/setas mover · E interagir/esconder · Q dash na última direção · P/F2 screenshot · H ajuda · Espaço pausa · R reiniciar · Esc sair.

## Android (.apk)

**Arquivo:** `YandereDemonia.apk` (~21 KB, Android 7.0+)

1. Baixe o APK no celular e toque nele para instalar.
2. Se o Android pedir, permita **instalar apps de fontes desconhecidas**
   para o navegador/gerenciador de arquivos usado no download.
3. Abra **Yandere Demônia** na tela inicial. Jogue com os botões na tela
   ou deslizando o dedo sobre o mapa.

O APK é assinado com chave debug (não é build de Play Store) e contém uma
versão jogável HTML5 do jogo dentro de um WebView — com o mesmo sistema
de missões dos Dias 1 a 3 da versão PC.

## Como foram gerados

Scripts reproduzíveis em `builds/`:

- `builds/build-windows.sh` — publica o cliente C# para win-x64
  (self-contained) e cross-compila `yandere_core.dll` do C++ com zig cc.
- `builds/build-android.sh` — compila o app Android com JDK + build-tools
  oficiais (aapt2/d8/zipalign/apksigner), sem Gradle.

SHA-256 desta entrega:

- `YandereDemonia-Windows.zip`: `bd964e1ed8003deed1c6e837fbb52bcd7ddac5ca9f2365a2d8fc55c9f9d8f9ba`
- `YandereDemonia.apk`: `06c74e05fbf241bc27606f8c39bea8f31bc8d87d2bd24b43e95545f824400429`


## Changelog v0.4.0

- **Sistema de missões**: 8 missões em 3 dias, idênticas no PC e no Android —
  coletar corações, observar o Ren sem ser vista, espantar rival,
  esconder-se no armário, entregar um presente e confessar sob a sakura.
  Painel da missão atual na tela, recompensas de sanidade/obsessão e
  confissão liberada só na última missão.
- Tom menos caricatura: uniforme sailor branco/marinho com laço vermelho,
  pátio claro com fonte e sakuras no APK.
- APK versionCode 3 / 0.4.0; cliente Windows mostra a missão atual.

SHA-256 v0.4.0: APK `06c74e05fbf241bc27606f8c39bea8f31bc8d87d2bd24b43e95545f824400429` · Windows `bd964e1ed8003deed1c6e837fbb52bcd7ddac5ca9f2365a2d8fc55c9f9d8f9ba`

## Changelog v0.3.0

- Correções de bugs: professora/rivais não travam mais em paredes (pathfinding BFS),
  dash vai na última direção com cooldown, vitória não vira derrota no mesmo turno,
  Ren passeia sem teleporte, esconderijo no armário funciona, colisão com NPCs,
  input inválido não consome turno.
- APK: personagens desenhados em canvas (sem emoji), pétalas animadas, sons WebAudio,
  telas de pausa/ajuda/vitória/derrota e detecção da GPU/API gráfica do aparelho
  (WebGL sobre ANGLE/Vulkan na maioria dos Android modernos; Vulkan nativo 1.4
  depende do driver — texto honesto na tela de ajuda).
- Windows: ajuda (H), pausa, reiniciar (R), screenshot com carimbo de data em art/
  ao lado do .exe, `--help` e erro amigável se a DLL estiver faltando.

SHA-256 v0.3.0: APK `57c75a06e98157071c60b4f7f619eb53f9a40c664ed10c4e0e6c6ee552efeccf` · Windows `b3fbdbaee419dc2b8bf14b42d2ad21fd4b51d2fd5268fb708af84974184e0735`
