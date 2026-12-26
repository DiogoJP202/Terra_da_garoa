# Registro de decisões

Adicione novas entradas no fim. Decisão revertida não é apagada: muda para `Substituída por D-0XX`.

Estados: `Aceita`, `Provisória`, `Aberta`, `Substituída`.

| ID | Decisão | Estado |
|---|---|---|
| [D-001](#d-001-unreal-engine-574) | Unreal Engine 5.7.4 | Aceita |
| [D-002](#d-002-projeto-blank-c) | Projeto Blank C++ | Aceita |
| [D-003](#d-003-um-único-módulo-c) | Um único módulo C++ | Aceita |
| [D-004](#d-004-referência-de-desempenho-é-gpu-integrada) | Referência de desempenho é GPU integrada | Aceita |
| [D-005](#d-005-ray-tracing-desligado) | Ray Tracing desligado | Aceita |
| [D-006](#d-006-renderer-forward-sem-lumen) | Renderer: Forward, sem Lumen | Provisória |
| [D-007](#d-007-git-com-lfs-e-github-privado) | Git com LFS e GitHub privado | Aceita, em parte substituída |
| [D-008](#d-008-visualstudiotools-é-opcional-e-não-versionado) | VisualStudioTools opcional | Aceita |
| [D-009](#d-009-combate-único-entre-perspectivas) | Combate único entre perspectivas | Aceita |
| [D-010](#d-010-perspectiva-e-esquema-de-controle) | Câmera fixa; controles em aberto | Parcial |
| [D-011](#d-011-mecânica-central) | Mecânica central | Aberta |
| [D-012](#d-012-sem-gameplay-ability-system-e-sem-gameplay-cameras) | Sem GAS e sem Gameplay Cameras | Aceita |
| [D-013](#d-013-zona-de-câmera-com-duas-caixas) | Zona de câmera com duas caixas | Aceita |
| [D-014](#d-014-resolução-nativa-em-telas-com-escala) | Resolução nativa em telas com escala | Aceita |
| [D-015](#d-015-regras-do-teste-de-mira) | Regras do teste de mira | Provisória, em parte substituída |
| [D-016](#d-016-mira-pelo-corpo-com-ajuste-do-cursor) | Mira pelo corpo, com ajuste do cursor | Provisória |
| [D-017](#d-017-visual-psx-por-estilos) | Visual PSX por estilos | Provisória |
| [D-018](#d-018-som-em-metros-com-audição-própria) | Som em metros, com audição própria | Provisória |
| [D-019](#d-019-estados-da-criatura-em-c) | Estados da criatura em C++ | Provisória |
| [D-020](#d-020-indício-sem-autor) | Indício sem autor | Provisória |
| [D-021](#d-021-protótipo-da-criatura-antes-de-inventário-e-combate) | Protótipo da criatura antes de inventário e combate | Provisória |
| [D-022](#d-022-navegação-e-portas-da-criatura) | Navegação e portas da criatura | Provisória |
| [D-023](#d-023-correr-não-escapa-da-criatura) | Correr não escapa da criatura | Provisória |
| [D-024](#d-024-a-porta-da-rua-se-fecha-sozinha) | A porta da rua se fecha sozinha | Provisória |
| [D-025](#d-025-o-telefone-antes-do-teste-do-m1) | O telefone antes do teste do M1 | Aceita |
| [D-026](#d-026-repositório-público-no-github) | Repositório público no GitHub | Aceita |
| [D-027](#d-027-o-passo-manda-na-animação-e-no-ruído) | O passo manda na animação e no ruído | Aceita |
| [D-028](#d-028-a-fundação-antes-da-mecânica-central) | A fundação antes da mecânica central | Aceita |
| [D-029](#d-029-regras-em-c-e-telas-em-umg) | Regras em C++ e telas em UMG | Aceita |
| [D-030](#d-030-itens-e-documentos-são-fichas-com-id) | Itens e documentos são fichas com ID | Aceita |
| [D-031](#d-031-a-interação-devolve-um-resultado) | A interação devolve um resultado | Aceita |
| [D-032](#d-032-ser-pego-fere-e-solta) | Ser pego fere e solta | Provisória |
| [D-033](#d-033-save-em-dois-arquivos) | Save em dois arquivos | Aceita |
| [D-034](#d-034-puzzle-tranca-e-consequência-separados) | Puzzle, tranca e consequência separados | Aceita |
| [D-035](#d-035-porta-trancada-segura-os-dois) | Porta trancada segura os dois | Aceita |
| [D-036](#d-036-cenário-provisório-de-caixas-vestidas) | Cenário provisório de caixas vestidas | Provisória |

---

## D-001: Unreal Engine 5.7.4

- **Data:** 23/12/2026
- **Problema:** fixar uma versão para toda a equipe.
- **Alternativas:** 5.9.0, que traz integração MCP experimental.
- **Decisão:** 5.7.4 para todos.
- **Justificativa:** é a versão usada nos projetos anteriores da equipe. A 5.9 disponível era a primeira da série, sem uso pela equipe.
- **Consequências:** atualizar a engine passa a ser uma decisão registrada, feita em branch própria.

## D-002: Projeto Blank C++

- **Data:** 23/12/2026
- **Problema:** escolher a base do projeto.
- **Alternativas:** Third Person Template.
- **Decisão:** manter o Blank C++ já criado.
- **Justificativa:** o template da 5.7 traz três variantes de gameplay e coloca a câmera dentro do personagem, acoplamento que o projeto precisa evitar.
- **Consequências:** movimentação e câmera serão escritas por nós. Um manequim animado pode ser adicionado depois como conteúdo.

## D-003: Um único módulo C++

- **Data:** 23/12/2026
- **Alternativas:** módulos separados por sistema ou para testes.
- **Decisão:** um módulo, organizado em pastas por feature.
- **Justificativa:** vários módulos ajudam equipes e bases de código maiores.
- **Consequências:** as fronteiras entre sistemas dependem de disciplina e revisão, não do compilador.

## D-004: Referência de desempenho é GPU integrada

- **Data:** 23/12/2026
- **Problema:** definir em qual máquina o jogo precisa rodar bem.
- **Alternativas:** GPU dedicada de entrada.
- **Decisão:** notebook com Ryzen 7 5825U e Radeon integrada.
- **Justificativa:** combina com a estética, amplia o público e pode ser medida no dia a dia.
- **Consequências:** efeitos caros precisam se justificar por medição. A meta de 60 FPS é provisória, a confirmar com a equipe.

## D-005: Ray Tracing desligado

- **Data:** 23/12/2026
- **Problema:** o template da 5.7 vem com Ray Tracing ligado.
- **Decisão:** `r.RayTracing=False` e remoção da opção de proxies.
- **Justificativa:** a Unreal informa que a GPU de referência não oferece suporte, nenhum objetivo visual depende disso, e a opção gera variações extras de shaders.
- **Consequências:** reativar exige reiniciar o editor e recompilar shaders.

## D-006: Renderer Forward, sem Lumen

- **Data:** 23/12/2026. Provisória até a confirmação do Diogo.
- **Problema:** decidir sobre Lumen, Virtual Shadow Maps, Substrate, antialiasing, Forward e luz estática antes de existir arte.
- **Critério definido antes de medir:** GPU em até 8 ms no pior enquadramento, metade do orçamento de 60 FPS, porque a cena ainda não tem arte, efeitos nem inimigos. Se nada passar em 1080p, vale o mesmo limite em 640x360. Entre as aprovadas, fica a que preserva mais recursos.

GPU em ms no pior de três enquadramentos, medianas de execuções repetidas na máquina de referência (D-004):

| Configuração | 1080p | 640x360 | Passa? |
|---|---|---|---|
| R1: padrão da Unreal 5.7 | 159 a 185 | 28 a 37 | Não |
| R2: sem Lumen, com shadow maps comuns | 100 a 102 | 11 a 13 | Não |
| R3: R2 sem Substrate | 99 a 100 | 11 | Não |
| **R4: R3 com Forward** | 70 a 71 | **4,1** | **Sim, em 640x360** |
| R5: R3 com luz estática | 75 a 86 | 5,7 | Sim, em 640x360 |
| R4 sem antialiasing temporal | 22 a 23 | 4,1 a 4,3 | Sim, em 640x360 |
| R4 com MSAA | 29 | 4,2 | Sim, em 640x360 |

Confirmação com o protótipo completo (portas, interruptor, personagem e luzes corrigidas), duas execuções de cada, no pior enquadramento:

| Onde | 1080p | 640x360 |
|---|---|---|
| Pacote Development `c5c43aa` | 22,0 e 23,3 | 4,2 e 4,6 |
| `UnrealEditor -game` | 25,9 e 23,6 | 4,2 e 4,2 |

O quadro inteiro, com CPU, ficou entre 5,4 e 6,4 ms a 640x360 no pacote. Medir pelo editor é uma aproximação válida.

- **Decisão:** Forward, sem Lumen, sem Virtual Shadow Maps, sem Substrate, sem antialiasing temporal, com luz dinâmica.
- **Por que R4 e não R5:** as duas passam. A R4 mantém toda luz dinâmica: lâmpada que apaga, lanterna e porta que projeta sombra funcionam sem recalcular nada. Na R5 cada mudança de cenário exige assar a luz de novo, e luz assada não reage ao jogo.
- **Por que sem TSR:** o antialiasing temporal padrão custou 40 dos 68 ms em 1080p e borra os pixels que a estética quer mostrar. A medição de 640x360 já é feita sem ele.
- **Consequências:**
  - O jogo **não** cabe em 1080p nesta máquina. A resolução interna baixa vira requisito de desempenho, não só de estilo. O valor final é decidido na Fase 3.
  - No Forward, no máximo **quatro luzes dinâmicas com sombra** podem se sobrepor no mesmo ponto. Acima disso, alguma deixa de projetar sombra.
  - Não há reflexos em tempo real (Lumen ou SSR). Espelho ou piso molhado exigem outra técnica.
  - Trocar de renderer depois recompila shaders e obriga a revisar materiais e luzes.
- **Limites da medição:** a tabela comparativa foi feita com `UnrealEditor -game`, em geometria simples e sem personagem. Nela, uma das luzes da Sala 2 estava sem sombra nas linhas com Forward, por excesso de luzes vizinhas; a confirmação já tem todas as sombras. A R1 variou mais de 10% entre três execuções, e a R5 em 1080p também, com o computador em uso; nos dois casos até o menor valor está muito acima do limite. R2 e R3 incluem oclusão por campos de distância, cerca de 0,8 ms em 640x360, que o Forward não executa. Descontá-la não mudaria o resultado.
- **Cuidado ao repetir:** uma primeira rodada de confirmação chegou a 8,5 ms e foi descartada, porque o tempo de CPU dobrava junto com o de GPU em uma cena parada. O Windows registrou falta de memória virtual causada por outros programas no mesmo período.
- **Como reverter:** desfazer o commit desta decisão.

## D-007: Git com LFS e GitHub privado

- **Data:** 23/12/2026
- **Problema:** versionar binários com 2 ou 3 pessoas editando na Unreal.
- **Alternativas:** outro serviço Git; decidir depois.
- **Decisão:** Git com LFS, com o remoto no GitHub. Ele seria privado, o que a [D-026](#d-026-repositório-público-no-github) substituiu.
- **Justificativa:** o GitHub oferece bloqueio de arquivos do LFS, necessário para binários em equipe, e tem plano gratuito suficiente para começar.
- **Consequências:** o plano gratuito inclui 10 GiB de armazenamento e 10 GiB de banda por mês ([documentação](https://docs.github.com/en/repositories/working-with-files/managing-large-files/about-storage-and-bandwidth-usage)). O atributo `lockable` só entra com o remoto.

## D-008: VisualStudioTools é opcional e não versionado

- **Data:** 23/12/2026
- **Problema:** o Visual Studio instalou seu plugin de integração dentro do projeto.
- **Alternativas:** versionar o plugin; removê-lo.
- **Decisão:** marcar como `Optional` no `.uproject` e ignorar no Git.
- **Justificativa:** é uma ferramenta pessoal de IDE. Quem não usa Visual Studio não deve compilar nem depender dela.
- **Consequências:** cada programador instala a sua cópia pelo Visual Studio.

## D-009: Combate único entre perspectivas

- **Data:** reunião de gameplay anterior a 23/12/2026
- **Decisão:** um sistema de combate compartilhado, sem versões por câmera.
- **Consequências:** dano, estados e uso de armas não podem consultar a câmera ativa.

## D-010: Perspectiva e esquema de controle

- **Data:** aberta em 23/12/2026
- **Alternativas:** A, câmera fixa com tanque; B, câmera fixa com movimento relativo; C, terceira pessoa; ou combinação.
- **Decisão sobre a câmera:** fixa, por zonas. Confirmada em 23/12/2026 pelo desenvolvedor responsável, antes do playtest com pessoas de fora. A terceira pessoa está descartada.
- **Decisão sobre o controle:** aberta entre A (tanque) e B (movimento relativo à câmera). As fases 1 e 2b permitem compará-los com movimento, interação e combate no mesmo trecho.
- **Justificativa:** a registrar pela equipe. Ela fará falta ao explicar a escolha no TCC.
- **Consequências:** a opção C saiu do protótipo, com a câmera, a mira central e o giro pelo mouse. A última versão com ela é o commit `0d6aa18`. O playtest compara só A e B.

## D-011: Mecânica central

- **Data:** aberta em 23/12/2026
- **Alternativas:** escritório mental e investigação, sanidade, recarga interativa, cura contextual.
- **Decisão:** aberta. Precisa sair antes do inventário (portão G2 do [roadmap](ROADMAP.md)).

## D-012: Sem Gameplay Ability System e sem Gameplay Cameras

- **Data:** 23/12/2026
- **Problema:** escolher entre sistemas prontos da Unreal e componentes próprios.
- **Decisão:** componentes próprios e simples.
- **Justificativa:** o escopo atual tem duas armas e poucos estados, e o Gameplay Cameras é experimental na 5.7.
- **Consequências:** reavaliar o GAS se surgirem muitos efeitos temporários combinados.

## D-013: Zona de câmera com duas caixas

- **Data:** 23/12/2026
- **Problema:** com uma caixa só, andar em cima da borda de uma zona dentro de outra alterna a câmera a cada passo.
- **Alternativas:** tempo mínimo entre cortes, que atrasaria cortes legítimos.
- **Decisão:** entrar pela caixa menor e sair pela maior, com folga de 30 cm.
- **Consequências:** zonas vizinhas podem se sobrepor na folga, e portas precisam ficar fora dessa faixa. O teste `Prototype.MapSetup` verifica isso.

## D-014: Resolução nativa em telas com escala

- **Data:** 23/12/2026
- **Problema:** com escala de 125% no Windows, comum em notebooks, o jogo em 1080p rodava em 1536x864 e a imagem era esticada.
- **Decisão:** `bAllowHighDPIInGameMode=True`.
- **Justificativa:** sem isso a medição usava outra resolução sem avisar, e o alinhamento de pixels do estilo PSX ficaria errado.
- **Consequências:** textos de interface precisam escalar com a altura da tela.

## D-015: Regras do teste de mira

- **Data:** 23/12/2026
- **Problema:** comparar as três opções de câmera também em combate ([D-010](#d-010-perspectiva-e-esquema-de-controle)), sem que a diferença venha de outra coisa além da câmera e do controle.
- **Alternativas para a mira com câmera fixa:** cursor do mouse, mais preciso, mas incapaz de acertar o que a câmera não mostra; ou as duas formas no mesmo teste, que levariam o playtest de três para cinco combinações.
- **Decisão:**
  - Em A e B, a arma trava sozinha no alvo mais próximo à frente do corpo. Em C, segue o centro da tela.
  - Mirar prende os pés nas três opções.
  - O tiro sai do corpo, e não da câmera. Tiro e faca são o mesmo ataque com números diferentes.
  - Um dos alvos avança até o jogador, sem causar dano.
- **Justificativa:** se só a opção C andasse mirando, o teste compararia duas regras de combate. O alvo que avança mostra se dá para mirar e fugir em cada câmera, o que um alvo parado não mostra.
- **Consequências:** a trava acerta quase sempre, então a taxa de acerto não compara C com as outras duas. Ver [TESTING.md](TESTING.md#playtests).
- **Estado:** provisória. Vale para o teste. As regras do combate definitivo saem do portão G1. O que trata da opção C ficou como histórico, porque ela foi removida. A trava automática deixou de ser a mira padrão: ver [D-016](#d-016-mira-pelo-corpo-com-ajuste-do-cursor).

## D-016: Mira pelo corpo, com ajuste do cursor

- **Data:** 23/12/2026
- **Problema:** ao jogar o teste, Diogo apontou que a mira estava automática ([D-015](#d-015-regras-do-teste-de-mira)), e que a ideia é o jogador ter mais controle sobre ela. Isso sem abandonar a câmera fixa.
- **Alternativas:** cursor livre, com o corpo virando para ele, mais preciso, mas ruim com alvos distantes em 640x360; só o corpo, lento; câmera por cima do ombro ao mirar, que reabriria a [D-010](#d-010-perspectiva-e-esquema-de-controle).
- **Decisão:**
  - As teclas viram o corpo, e o mouse desvia a mira até 15° para os lados e 20° na altura. É igual em A e B.
  - A altura só vale com o cursor sobre um alvo. Fora dele o tiro sai reto.
  - O cursor acompanha o corpo quando as teclas o viram, e volta à frente cada vez que a arma sobe.
  - Na tela aparece só o laser vermelho, da arma até onde o tiro vai bater. O cursor não é desenhado, por pedido de Diogo depois de jogar.
  - Mirando, o corpo vira a 110°/s nos dois controles.
  - Um golpe na cabeça causa o dobro do dano. Os alvos parados têm vida 2, e o que avança, 4.
  - A faca tem dois golpes, que saem ao soltar o botão: toque, rápido; segurar 0,5 s, forte e com empurrão.
  - A trava continua na tecla `T`, só para comparar.
- **Justificativa:** o corpo como base mantém o peso dos clássicos e alcança alvos que a câmera não mostra. O cursor dá precisão e um motivo para arriscar a cabeça. A trava mira no centro do corpo e nunca acerta a cabeça: é segura, mas gasta mais tiros.
- **Consequências:** em B, o giro mirando caiu de 600°/s para 110°/s. O teclado só tem oito direções, e no giro rápido o corpo saltava entre elas. A taxa de acerto volta a dizer algo no playtest, porque acertar depende da pessoa.
- **Estado:** provisória. Falta jogar e ajustar os valores. As regras do combate definitivo saem do portão G1.

## D-017: Visual PSX por estilos

- **Data:** 24/12/2026
- **Problema:** a arte precisa de regras antes de produzir muito, e o visual precisa caber em uma GPU integrada ([D-004](#d-004-referência-de-desempenho-é-gpu-integrada)).
- **Alternativas:** plugin pronto de estilo PSX, que esconderia o que a equipe precisa explicar; filtro só na imagem, sem tremor nem distorção; efeitos sempre ligados, sem opção.
- **Decisão:**
  - Três estilos em Data Assets: PS1, com tudo; Suave, sem tremor e distorção; Limpo, só com o pixel grande.
  - 360 linhas, 32 níveis por canal com pontilhado 4x4, vértices em uma grade de 240 linhas e metade da distorção do PS1.
  - Cada pixel do jogo ocupa um número inteiro de pixels da tela. Por isso 240 linhas ficou de fora: não divide 1080.
  - Um material-base, `M_PSX`, para todas as superfícies.
  - Texturas de 64 px por metro, até 256 px, sem filtro nem mipmaps.
  - Chão molhado com cópia invertida do que brilha, garoa em planos presos à câmera e névoa por altura.
- **Justificativa:** separar estilo de conteúdo deixa a equipe comparar com uma tecla, e o Suave já serve de base para uma opção de acessibilidade. As soluções da rua evitam o que esta GPU não paga: reflexo em tempo real, partículas em quantidade e névoa volumétrica.
- **Medição:** GPU em ms no pacote `2e701d0`, na máquina de referência, em tela cheia a 1080p. Medianas; duas rodadas na rua, uma no mapa antigo.

| Onde | 360 linhas | 270 linhas |
|---|---|---|
| Rua, estilo PS1, três câmeras | 4,9 a 5,2 | 3,6 a 3,9 |
| `L_Prototype_Camera`, estilo Limpo | 4,0 a 4,7 | 2,9 a 3,3 |

O limite da [D-006](#d-006-renderer-forward-sem-lumen) é 8 ms. O quadro inteiro, com CPU, leva de 6,2 a 6,8 ms na rua em 360 linhas. Uma rodada anterior chegou a 27 ms e foi descartada: outros programas usavam a GPU, e o mapa antigo também ficou lento.

- **Consequências:**
  - Chão e parede precisam de faces de até 1 m e de vértices casados entre peças vizinhas. As regras estão em [ART_PIPELINE](ART_PIPELINE.md).
  - Texto pequeno na cena não se lê. O que o jogador precisa ler vai também na interface.
  - Em janela cuja altura não é múltipla do pixel, sobra uma emenda fina. Em tela cheia a 720p, 1080p, 1440p e 4K não acontece.
  - O reflexo nas poças só mostra o que foi copiado à mão. Personagem e objetos comuns não aparecem nele.
- **Estado:** provisória. A equipe decide 360 ou 270 linhas, PS1 ou Suave como padrão, paleta, 64 px por metro e se a rua transmite o clima do jogo.

## D-018: Som em metros, com audição própria

- **Data:** 24/12/2026
- **Problema:** a criatura precisa ouvir pela porta aberta e não pela parede, e a chuva precisa cobrir passos sem calar um tiro.
- **Alternativas:** audição nativa da Unreal, que mede em linha reta, ignora paredes e entrega quem fez o som; esfera de alcance; raio até a criatura; multiplicador global por clima; acústica física.
- **Decisão:** salas ligadas por aberturas. Cada ruído tem um alcance em metros, e a margem é o alcance vezes a audição, menos o caminho, as portas e o ruído de fundo. A chuva é um ruído que nasce na rua e entra pelas aberturas. A mesma conta define o volume que o jogador ouve.
- **Justificativa:** dá para calcular de cabeça, funciona dentro e fora de casa sem exceção e diz por qual porta o som chegou.
- **Consequências:** cada cenário precisa marcar salas e aberturas. Serve para interiores e ruas curtas, não para uma cidade aberta. Regras completas em [AI/SOUND](AI/SOUND.md).
- **Estado:** provisória. No código desde 24/12/2026, com a chuva. Vira aceita se o protótipo do Ouvinte passar no teste com jogadores.

## D-019: Estados da criatura em C++

- **Data:** 24/12/2026
- **Problema:** escolher como a criatura decide o que fazer.
- **Alternativas:** StateTree com Utility, que era a hipótese inicial; Behavior Tree; GOAP e HTN; só notas.
- **Decisão:** cinco estados explícitos em C++. Uma nota escolhe só qual indício seguir. A decisão fica no controller, separada de som, memória e corpo.
- **Justificativa:** com cinco estados, as regras cabem em testes rápidos e aparecem no diff do Git. StateTree custaria dois plugins e um asset binário.
- **Consequências:** o game designer ajusta números, mas não o fluxo. Trocar por StateTree se houver mais de 8 estados, se o designer precisar editar o fluxo ou se outra criatura pedir outra estrutura. Comparação em [AI/ARCHITECTURE](AI/ARCHITECTURE.md#comparação-dos-modelos).
- **Estado:** provisória. No código desde a entrega 1 do M1.

## D-020: Indício sem autor

- **Data:** 24/12/2026
- **Problema:** a criatura não pode saber onde o jogador está sem ter percebido algo, nem por engano de programação.
- **Alternativas:** passar o autor do ruído e confiar que ninguém vai usar; filtrar depois.
- **Decisão:** a criatura recebe só lugar aproximado, incerteza, hora, força e tipo. O autor não sai do sistema de som. `Enemy/` não inclui código do jogador, da câmera nem do protótipo, e um teste confere os `#include`.
- **Justificativa:** o dado que não existe do lado dela não vaza.
- **Consequências:** o ataque usa contato com o que estiver ao alcance, e não a posição do jogador. Depurar exige o painel que mostra a conta.
- **Estado:** provisória. No código desde a entrega 1 do M1. O teste também proíbe, em `Enemy/`, os nomes que dariam a posição exata de alguém.

## D-021: Protótipo da criatura antes de inventário e combate

- **Data:** 24/12/2026
- **Problema:** o inimigo estava na Fase 6, atrás de três fases que esperam decisões da equipe. A entrega é em até 3 meses.
- **Alternativas:** manter na Fase 6; fazer depois da interação.
- **Decisão:** um protótipo pequeno do Ouvinte, em caixas cinza e sem combate, é a próxima etapa (Fase 2c).
- **Justificativa:** ele não depende de nada bloqueado e responde cedo se a ideia central funciona. Também dá base para a [D-011](#d-011-mecânica-central).
- **Consequências:** a porta e o objetivo do teste são provisórios e serão refeitos na Fase 2. Inventário, combate, escritório mental e sanidade precisam encolher para caber no prazo; o corte proposto está no [roadmap](ROADMAP.md#proposta-de-corte-para-o-prazo).
- **Estado:** provisória. A ordem foi aprovada pelo responsável técnico; o corte espera a equipe.

## D-022: Navegação e portas da criatura

- **Data:** 24/12/2026
- **Problema:** com os ajustes padrão da Unreal, nenhuma rota passa por uma porta de 0,90 m. Em um teste com três portas, foram 0 de 25 tentativas em cada uma.
- **Alternativas:** portas mais largas, que mudariam a regra de escala da arte; ligação de navegação em cada porta, que a rota não é obrigada a usar quando a malha já atravessa o vão; tirar a colisão da criatura.
- **Decisão:** malha de navegação com raio de 32 cm e célula de 5 cm, em `Config/DefaultEngine.ini`. A criatura tem 30 cm de raio. As portas não entram na malha: ela anda até esbarrar em uma, para, abre em cerca de 1 s e segue. Entram os módulos `AIModule` e `NavigationSystem`, que já vêm com a engine. Nenhum plugin.
- **Justificativa:** com esse ajuste, passaram 25 de 25 em cada porta. Achar a porta encostando nela combina com uma criatura cega e usa menos peças.
- **Consequências:** toda criatura que ande por portas precisa caber em 0,60 m de largura. A malha fica mais detalhada, e o custo em um cenário maior ainda não foi medido. Portas abertas por ela ficam abertas.
- **Estado:** provisória, até o cenário definitivo do M3.

## D-023: Correr não escapa da criatura

- **Data:** 24/12/2026
- **Problema:** a proposta dava 3,2 m/s à criatura e 3,6 m/s ao jogador correndo. No mapa de verdade, sair correndo até o documento e voltar ganhava mais que andar com cuidado, o contrário do que o jogo quer ensinar. E ela parava para avisar o golpe, então bastava continuar correndo: 7 de 8 golpes erraram na primeira partida interna.
- **Alternativas:** aumentar só o barulho da corrida; cansaço; golpe sem aviso, que seria injusto; aumentar o alcance do braço, que pareceria trapaça.
- **Decisão:** caçando, ela corre a 4,4 m/s, e o aviso de 0,6 s é dado correndo. O primeiro encontrão da partida continua dando 1,2 s de folga.
- **Justificativa:** o que deve salvar é o silêncio, uma porta entre os dois ou a rua. No robô que nunca se esconde, em 60 partidas de cada, correr ganhava 18%, andar, 30%, e andar escutando, 47%. Depois da [D-024](#d-024-a-porta-da-rua-se-fecha-sozinha), correr caiu para 3%, e os outros quase não mudaram.
- **Consequências:** fugir em linha reta falha, e o jogador precisa perceber isso já no primeiro encontrão. Se os jogadores acharem injusto, o número a mexer é `HuntSpeed`, em `DA_Creature`. Os resultados estão em [AI/PROTOTYPE](AI/PROTOTYPE.md#jogador-robô-no-mapa-de-verdade).
- **Estado:** provisória. Quem decide é o teste com pessoas.

## D-024: A porta da rua se fecha sozinha

- **Data:** 25/12/2026
- **Problema:** na chuva, quem entrava no prédio e largava a porta da rua aberta já ganhava a cobertura da chuva, sem ter decidido nada. Abrir a janela do corredor, que devia ser a escolha esperta, não acrescentava.
- **Alternativas:** deixar como estava e confiar só no que cada pessoa contar no teste; fazer a chuva que entra pela porta valer menos que a da janela, o que criaria uma exceção na regra do som.
- **Decisão:** só a porta da rua tem mola. Ela fica 3 s aberta e se fecha em 1 s. Com alguém no vão, espera. As portas de dentro e a janela continuam como foram deixadas.
- **O ruído da mola tem nome próprio,** "porta se fechando sozinha", e alcance de 4 m. Sem isso, o registro diria que a pessoa fechou a porta com cuidado.
- **Justificativa:** no robô que anda ou escuta, em 120 partidas por condição, a chuva sozinha levava de 38% para 63% de vitórias, e a janela não mudava isso (60%). Com a mola, a chuva sozinha não ajuda (38%), e abrir a janela leva a 52%.
- **Consequências:** fugir para a rua ficou mais difícil, porque é preciso abrir a porta com ela atrás. O robô que corre no seco caiu de 18% para 3%. Se os jogadores acharem injusto, o número a mexer é `Spring Seconds`, na `Porta_Rua` do mapa: zero desliga a mola. Todas as medições estão em [AI/PROTOTYPE](AI/PROTOTYPE.md#jogador-robô-no-mapa-de-verdade).
- **Estado:** provisória. Quem decide é o teste com pessoas.

## D-025: O telefone antes do teste do M1

- **Data:** 25/12/2026
- **Problema:** o M2 só começaria depois do teste com cinco pessoas, que ainda não aconteceu. E a proposta punha o telefone na recepção, a única entrada do prédio.
- **Alternativas:** esperar o teste; fazer o M2 inteiro, com o risco de jogar fora a chuva que acaba e o sapato molhado; um número que o personagem lembra sozinho, mais simples, em que nada é digitado.
- **Decisão:** só o telefone avança. Há um aparelho na sala de serviço, que ajuda, e outro na recepção, que atrapalha. O jogador lê os dois ramais em um bilhete e disca os números no orelhão, em um telefone de disco, com a mão do personagem na tela.
- **Justificativa:** a criatura segue o toque com ou sem chuva, então o telefone vale qualquer que seja o resultado do teste. Digitar faz da investigação um conhecimento de quem joga: quem perde e recomeça já sabe o ramal. As partidas que levaram à sala de serviço, e as que conferiram a previsão com o telefone pronto, estão em [AI/PROTOTYPE](AI/PROTOTYPE.md#onde-pôr-o-telefone).
- **Consequências:** o mapa do M1 não muda, e o telefone ganha um mapa próprio. O disco sugere uma época, que a história ainda não definiu: é pergunta para o Luiz.
- **Estado:** aceita em 25/12/2026, depois da partida do desenvolvedor: o telefone fica no jogo. A época da história continua em aberto.

## D-026: Repositório público no GitHub

- **Data:** 25/12/2026
- **Problema:** o projeto existia em um único computador. A [D-007](#d-007-git-com-lfs-e-github-privado) previa um repositório privado.
- **Alternativas:** repositório privado, aberto só no fim do TCC.
- **Decisão:** repositório público, em <https://github.com/DiogoJP202/Terra_da_garoa>, com a `main` e as tags.
- **Justificativa:** escolha do desenvolvedor, depois de ver o que ficaria à vista.
- **Consequências:** qualquer pessoa lê o código, os documentos e o histórico, e fechar depois não apaga as cópias já feitas. Senha, token e contato de pessoas não entram em commit. Não há arquivo de licença: os direitos continuam com a equipe. O remoto só tem o que foi enviado, e cada envio continua dependendo de autorização.

## D-027: O passo manda na animação e no ruído

- **Data:** 25/12/2026
- **Problema:** com um corpo animado, dois sistemas precisam saber quando o pé encosta no chão: a imagem e o som que a criatura ouve.
- **Alternativas:** um aviso dentro da animação, que é o caminho mais comum na Unreal; animação pelo tempo, com a velocidade ajustada; o plugin da Unreal que casa animação e distância.
- **Decisão:** uma regra do jogo, `FTDGStepCycle`, conta em que ponto do passo o corpo está, de 0 a 1, pela distância andada. A animação lê esse número, e o ruído sai quando ele passa pelo ponto em que um pé encosta. Um componente em C++ entrega os números, e um Animation Blueprint mistura as animações.
- **Justificativa:** o ruído decide se a criatura encontra o jogador. Se saísse da animação, trocar uma caminhada mudaria a dificuldade do jogo, e as partidas do robô, que rodam sem imagem, não valeriam. A conta é uma divisão, e não pede plugin.
- **Medição:** o robô jogou 160 partidas antes e 160 depois, com as mesmas sementes: venceu 42% (margem de 35 a 50) e 39% (32 a 47). As margens se cruzam, então não há sinal de que o jogo mudou.
- **Custo:** GPU em ms nos pacotes `399990c` e `f7dd82c`, iguais fora a textura do boneco, na máquina de referência, na tomada e a 1080p, sem abrir janela (`-RenderOffscreen`). Medianas de cada câmera, em duas rodadas por mapa.

| Mapa | 360 linhas | 270 linhas |
|---|---|---|
| `L_Prototype_Camera` | 3,7 a 4,2 | 2,9 a 3,2 |
| `L_Prototype_Street` | 4,4 a 4,6 | 3,4 a 3,7 |
| `L_Prototype_Creature` | 3,8 a 4,4 | 3,0 a 3,3 |
| `L_Prototype_Phone` | 3,8 a 4,4 | 3,0 a 3,4 |

O limite da [D-006](#d-006-renderer-forward-sem-lumen) é 8 ms. Com e sem o boneco na tela, a diferença fica perto de 0,1 ms, menor do que a que existe entre duas rodadas iguais. A animação leva de 0,1 a 0,2 ms de CPU por quadro. As rodadas em que outro programa atrapalhou foram repetidas.

- **Consequências:** toda animação de andar começa com o pé esquerdo encostando, tem o direito na metade e não sai do lugar. Um teste confere. O tamanho do passo passa a variar com a velocidade, e de costas ele encurta de 75 para 58 cm.
- **Estado:** aceita em 25/12/2026, junto com o boneco, depois da partida do desenvolvedor.

## D-028: A fundação antes da mecânica central

- **Data:** 25/12/2026
- **Problema:** o roadmap deixava inventário, save e puzzles esperando a escolha da mecânica central e a planta da primeira fase. Nenhuma das duas tem data, e o prazo é curto.
- **Alternativas:** esperar; ou fazer só o inventário.
- **Decisão:** adiantar o que não depende delas: inventário, documentos, inspeção, vida, save, puzzle e trancas (fases 2 e 4), com conteúdo de teste e um mapa jogável do começo ao fim.
- **Justificativa:** escolha do desenvolvedor. São peças que qualquer versão do jogo usa, e a equipe passa a montar uma fase sem programar cada objeto.
- **Consequências:** a [D-011](#d-011-mecânica-central) continua aberta. Textos, nomes e objetos do mapa são de teste e não valem como história. O estado de cada etapa está em [P0_STATUS](P0_STATUS.md).

## D-029: Regras em C++ e telas em UMG

- **Data:** 25/12/2026
- **Problema:** a equipe precisa mudar a aparência das telas sem mexer nas regras, e as regras precisam de teste sem abrir janela.
- **Alternativas:** o HUD desenhado por código, que servia aos protótipos; telas inteiras em Blueprint, com a lógica dentro delas.
- **Decisão:** cada tela tem uma classe C++, que sabe o que mostrar e o que cada tecla faz, e um Widget Blueprint, que só desenha. Um único componente do controller, `UTDGInterfaceComponent`, abre e fecha telas, pausa o jogo e devolve os controles. O módulo passou a usar `UMG`, `Slate` e `SlateCore`, da própria Unreal.
- **Justificativa:** tecla presa, mouse solto e jogo pausado nascem de vários donos para a mesma coisa. Com um dono só, cada combinação cabe em um teste.
- **Consequências:** inventário, vida, save e puzzle não conhecem a interface, e um teste confere. As telas são desenhadas em 640×360 e ampliadas 2, 3 ou 4 vezes, para a letra não borrar. Os mapas de protótipo continuam com o HUD antigo.
- **Custo:** GPU em ms no pacote `c08fc4b`, no escritório do mapa novo, a 1080p e 360 linhas, em duas rodadas: 4,7 sem tela, 6,2 com o inventário ou a inspeção parada e 7,6 com o objeto girando. O limite é 8, e o quadro inteiro, no pior caso, leva 9,6 ms. Ao fechar, volta a 4,7. Uma terceira rodada, no pacote `2f8e834`, deu até 4% a mais. Abrir e fechar as telas 100 vezes não deixou nenhum objeto a mais na memória. Se um dia faltar folga, o primeiro corte é o cenário, que continua sendo desenhado atrás da tela cheia.

## D-030: Itens e documentos são fichas com ID

- **Data:** 25/12/2026
- **Problema:** criar um item não pode pedir código, e renomear um arquivo não pode estragar um save.
- **Alternativas:** uma tabela de dados única, que não aceita edição por duas pessoas ao mesmo tempo; o nome do arquivo como identificação.
- **Decisão:** cada item, documento e receita é um Data Asset com um `Id` próprio, achado pelo Asset Manager. O que um item aceita (usar, combinar, descartar, examinar) é calculado a partir da ficha, sem lista de permissões. Documentos e pistas ficam em uma coleção à parte do inventário.
- **Justificativa:** uma só fonte de verdade para cada pergunta. A partida da criatura e o objetivo do mapa perguntam à mesma coleção se o jogador tem o papel.
- **Consequências:** toda operação do inventário acontece em uma cópia, que só vale se der certo inteira: nada some, duplica ou é gasto pela metade. Os campos `CustomState`, `InteractionTags` e `AudioReferences`, sugeridos na diretriz, ficaram de fora até um item precisar deles. O `Id` não muda depois que alguém salvou.

## D-031: A interação devolve um resultado

- **Data:** 25/12/2026
- **Problema:** a porta não pode conhecer a tela, mas quem joga precisa saber por que ela não abriu.
- **Alternativas:** o objeto avisar a interface; textos fixos por tipo de objeto.
- **Decisão:** `Interact` devolve se deu certo, a frase e o que mostrar: um documento, um objeto ou um puzzle. Quem mostra é a interface. A interação ganhou um canal de colisão só dela, `TDGInteraction`.
- **Justificativa:** a mesma porta serve ao HUD antigo, às telas novas e aos testes.
- **Consequências:** todo objeto também avisa o Blueprint quando ganha foco, começa, termina, recusa, recebe um item ou muda de estado, mas as regras não podem depender desses avisos. `WeaponTrace`, `EnemySense` e `Interactable`, sugeridos na diretriz, não foram criados: nada hoje precisa que a arma ou a criatura vejam o cenário de outro jeito.

## D-032: Ser pego fere e solta

- **Data:** 25/12/2026
- **Problema:** nos protótipos, ser pego termina a partida. Com exploração, itens e save, isso puniria demais.
- **Alternativas:** voltar direto ao último registro; escapar apertando teclas.
- **Decisão:** ser pego custa 40 de 100 de vida, e ela solta quem pegou, com 3 s de folga. Sem vida, o jogador volta ao último registro. Os números ficam em um Data Asset, `DA_Capture`, e quem junta criatura e vida é o ator `ATDGEncounter`, posto no mapa.
- **Justificativa:** a criatura só ganhou a ordem de soltar. Percepção e velocidade não mudaram, e ela continua sem saber de vida ou de save.
- **Medição:** um robô jogou 16 partidas inteiras no mapa novo, escolhendo o passo só pelo que ouvia dela, sem se esconder nem usar o telefone. Em 6 terminou sem nenhum arranhão. Dá para concluir sem se ferir, mas não de qualquer jeito.
- **Consequências:** mapas sem esse ator, como os dois protótipos, continuam com a regra antiga.
- **Estado:** provisória até alguém jogar.

## D-033: Save em dois arquivos

- **Data:** 25/12/2026
- **Problema:** a gravação da Unreal não é atômica. Uma queda de energia no meio dela perderia o único save.
- **Alternativas:** um arquivo só; gravar em um temporário e trocar os nomes.
- **Decisão:** o save alterna `TerraDaGaroa_A.sav` e `_B.sav`, cada um com número de ordem e soma de conferência. Vale o mais novo que estiver inteiro. Carregar sempre reabre o mapa e só depois aplica o estado.
- **Justificativa:** o arquivo bom nunca é tocado enquanto o outro é gravado. Reabrir o mapa faz criatura, relógios e ouvintes nascerem de novo, sem sobras.
- **Custo:** gravar leva de 15 a 24 ms, um quadro mais longo no momento de bater o ponto. Voltar ao registro leva 0,1 s no pacote.
- **Consequências:** cada objeto que muda tem um ID gravado no mapa, criado ao pôr o objeto pelo editor e refeito ao copiá-lo. Um teste reprova ID repetido ou vazio. Não dá para registrar durante a caçada, preso, caindo ou sem espaço livre no ponto de volta. O que fica e o que volta ao começo está em [P0_STATUS](P0_STATUS.md#o-que-o-save-guarda).

## D-034: Puzzle, tranca e consequência separados

- **Data:** 25/12/2026
- **Problema:** o puzzle do Luiz ainda não chegou, e a fase vai ter mais de um.
- **Alternativas:** um puzzle por classe, com a gaveta e a porta dentro dele.
- **Decisão:** `UTDGPuzzleComponent` só recebe uma resposta inteira e diz se está certa. Quem a recolhe é outro: o cadeado na tela ou o disco do telefone. Quem sofre a consequência cumpre `ITDGReleasable`, uma função só. A tranca, `UTDGLockComponent`, é separada de estar aberto ou fechado, e é a mesma para porta e gaveta.
- **Justificativa:** número, telefone, chave e porta se combinam sem código novo.
- **Consequências:** saber o número basta para abrir o cadeado, mesmo sem ter achado a foto, como já acontece com o ramal: a investigação vira conhecimento de quem joga. Um teste reprova um mapa em que uma chave que some serve a duas fechaduras.

## D-035: Porta trancada segura os dois

- **Data:** 26/12/2026
- **Problema:** uma tranca que só vale para o jogador deixaria a criatura atravessar, e ela ficaria empurrando a porta.
- **Alternativas:** uma regra nova na criatura; tirar a porta da navegação para sempre.
- **Decisão:** porta trancada conta como passagem que não se atravessa, igual a uma janela, e corta a rota enquanto estiver trancada. O som passa como em qualquer porta fechada.
- **Justificativa:** a criatura já sabia o que fazer nesse caso: vai até perto, escuta e volta à ronda.
- **Consequências:** a navegação do mapa precisa aceitar mudanças com o jogo rodando (`Runtime Generation` em `Dynamic Modifiers Only`), e um teste reprova um mapa com tranca que esqueça isso. Os mapas antigos não mudaram. `E` usa a chave certa, se o jogador a tiver. A errada só se testa pelo inventário.

## D-036: Cenário provisório de caixas vestidas

- **Data:** 26/12/2026
- **Problema:** a demonstração precisa parecer um prédio brasileiro antes de a arte definitiva existir, e a planta vai mudar.
- **Alternativas:** caixas cinza; modelar cada sala no Blender.
- **Decisão:** paredes, pisos e tetos são caixas da Unreal com o material `M_PSXWorld`, que tira a textura da posição no mundo. Mover ou esticar uma parede não estica a textura. Portas, placas e móveis são modelos simples, feitos por script.
- **Justificativa:** a planta muda sem refazer arte.
- **Custo:** GPU em ms no pacote `c08fc4b`, medida como na [D-027](#d-027-o-passo-manda-na-animação-e-no-ruído) e sem som. Medianas de cada câmera, em duas rodadas.

| Mapa | 360 linhas | 270 linhas |
|---|---|---|
| `L_Prototype_Foundation`, nove câmeras | 3,9 a 4,5 | 2,8 a 3,4 |
| `L_Prototype_Creature`, antes da fundação | 3,4 a 3,8 | 2,7 a 2,9 |
| `L_Prototype_Creature`, depois | 3,3 a 3,8 | 2,7 a 3,1 |

O mapa antigo não encareceu, e a CPU do jogo também não: 2,1 a 2,4 ms por quadro antes e 2,1 a 2,6 depois, dentro do que varia de uma rodada para outra. A primeira rodada, com o computador frio, saiu 15% mais rápida e foi descartada. Arte e som definitivos ainda não entraram na conta.

- **Consequências:** cada sala tem as próprias paredes, para cada lado ter seu acabamento. O renderer só dá sombra a quatro luzes que se encostam. Passou disso, a sombra de uma delas some, e a luz atravessa a parede. Por isso cada luz com sombra alcança no máximo outras três, e um teste confere. Tudo fica em `Prototypes/Foundation/` até o artista trocar.
- **Estado:** provisória, à espera da equipe.
