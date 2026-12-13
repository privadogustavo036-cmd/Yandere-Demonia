# Downloads — Yandere Demônia

## Windows (.exe)

**Arquivo:** `YandereDemonia-Windows.zip` (~35 MB)

1. Baixe e extraia o ZIP em qualquer pasta.
2. Abra a pasta `YandereDemonia` e dê dois cliques em **`YandereDemonia.exe`**.
3. Não precisa instalar .NET — o build é self-contained. Mantenha
   `yandere_core.dll` (núcleo C++ do jogo) na mesma pasta do `.exe`.
4. Se o SmartScreen reclamar de "editor desconhecido", clique em
   **Mais informações → Executar assim mesmo** (sem assinatura digital paga).

Controles: WASD/setas mover · E interagir · Q dash demoníaco · P screenshot · Esc sair.

## Android (.apk)

**Arquivo:** `YandereDemonia.apk` (~13 KB, Android 7.0+)

1. Baixe o APK no celular e toque nele para instalar.
2. Se o Android pedir, permita **instalar apps de fontes desconhecidas**
   para o navegador/gerenciador de arquivos usado no download.
3. Abra **Yandere Demônia** na tela inicial. Jogue com os botões na tela
   ou deslizando o dedo sobre o mapa.

O APK é assinado com chave debug (não é build de Play Store) e contém uma
versão jogável HTML5 do jogo dentro de um WebView — mesma missão: coletar
5 corações, fugir da Professora Kaede e confessar para o Ren.

## Como foram gerados

Scripts reproduzíveis em `builds/`:

- `builds/build-windows.sh` — publica o cliente C# para win-x64
  (self-contained) e cross-compila `yandere_core.dll` do C++ com zig cc.
- `builds/build-android.sh` — compila o app Android com JDK + build-tools
  oficiais (aapt2/d8/zipalign/apksigner), sem Gradle.

SHA-256 desta entrega:

- `YandereDemonia-Windows.zip`: `13d0eb316c8a7c19b7b3528adc44687da39ba2d1d62e60e6ac440c2bbd5c4c72`
- `YandereDemonia.apk`: `5a1c3439c7cd5ba39622e04632061cbad85ac9acd776425ccb7245298462a9fb`
