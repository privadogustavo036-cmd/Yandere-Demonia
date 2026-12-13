# Design — Coração Obsessivo (jogo completo)

## Fantasia
Anime escolar/universitário sombrio e cômico: Yuna, demônia adulta disfarçada de estudante, tenta conquistar Ren sem revelar sua forma verdadeira para a academia inteira. O jogador controla a yandere — o humor vem do contraste entre fofura, obsessão e poderes demoníacos absurdos.

## Pilares
1. **Obsessão como recurso** — sobe perto do Ren e ao coletar corações; alta demais, Yuna perde o controle.
2. **Suspeita** — professora e câmeras detectam chifres/asas; armários e disfarces reduzem.
3. **Sanidade** — rivais e rejeições drenam; pudim, chá e sakura restauram.
4. **Poderes demoníacos** — dash com asas, olhar aterrorizante, transformar objetos em pudim (assinatura da casa), invisibilidade curta.

## Estrutura do jogo completo
- Dias letivos com horários (aulas, almoço, clube, festival).
- Rivais com rotinas próprias e eventos de ciúme.
- Finais: confissão aceita, forma demoníaca revelada, expulsa da academia, rainha do Reino Batata-Pudim (final secreto).
- Todos os personagens adultos (academia universitária), romance sem conteúdo explícito e conflito sem violência gráfica.

## Sistema de missões (v0.4.0)

Sequência de 8 missões em 3 dias, idêntica no núcleo C++, no APK e no
cliente Windows (estado exposto no JSON em `mission`):

| Dia | Missão | Objetivo | Recompensa |
|---|---|---|---|
| 1 | Primeiros fragmentos | Coletar 2 corações | +8 sanidade, −4 obsessão |
| 1 | De olho no Ren | Observar o Ren a 2–3 casas por 3 turnos sem a professora ver | +10 sanidade, −4 obsessão |
| 2 | Território marcado | Espantar 1 rival com E | +8 sanidade, −6 obsessão |
| 2 | Sombra no armário | Ficar escondida num armário por 3 turnos | +12 sanidade, −4 obsessão |
| 2 | Quase lá | Coletar 4 corações no total | +8 sanidade, −4 obsessão |
| 3 | Um presente discreto | Entregar presente ao Ren com 4+ corações | +14 sanidade, −8 obsessão |
| 3 | O último fragmento | Coletar o 5º coração | +10 sanidade, −4 obsessão |
| 3 | Sob a sakura | Confessar ao Ren com E | Final bom |

A confissão só é aceita na última missão; ações fora de ordem contam
quando fazem sentido (corações e rival espantada são cumulativos).
Tom menos caricatura: uniforme sailor branco/marinho com laço vermelho,
pátio claro com fonte e sakuras, personagens adultos e conflito sem
violência gráfica — mecânicas genéricas de simulador escolar, sem copiar
assets, nomes ou textos de outros jogos.

## Caminho gráfico
1. Protótipo atual: C++ simulação + renderizador anime 2D + cliente C#.
2. Alpha: sprites/modelos anime 3D estilizados (cel shading), iluminação dinâmica.
3. Beta na Angius: engine pesada, materiais PBR, cabelo/roupa com física, pós-processamento.
4. “Realista” de verdade exige assets 3D, captura de movimento e GPU — meta de longo prazo, não promessa do protótipo.
