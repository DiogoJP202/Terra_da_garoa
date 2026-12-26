# Guia de leitura do código

Para quem vai manter o projeto. Leia nesta ordem: cada passo usa apenas o que veio antes. Os commits da Fase 1 trazem as mesmas peças na ordem em que foram construídas: movimento, zonas, terceira pessoa, interação e playtest. Os da Fase 2b seguem com arma, mira, alvos e registro, e depois a mira pelo corpo, a cabeça e as duas facadas. A terceira pessoa foi removida, então só aparece no histórico.

## O quadro em uma linha

**Tecla → controller → locomotion → CharacterMovement → zona de câmera → diretor → corte → locomotion no quadro seguinte.**

```mermaid
sequenceDiagram
  participant T as Enhanced Input
  participant PC as ATDGPlayerController
  participant L as UTDGLocomotionComponent
  participant M as CharacterMovement
  participant Z as ATDGCameraZone
  participant D as UTDGCameraDirectorComponent
  T->>PC: HandleMove (WASD)
  PC->>D: GetViewYaw()
  PC->>L: SetMoveInput(input, ângulo da visão)
  L->>M: AddMovementInput(direção no mundo)
  M->>Z: a cápsula cruza a caixa de entrada
  Z->>D: EnterZone(esta zona)
  D->>D: troca a câmera, se a regra mandar
  D-->>PC: OnCameraCut(ângulo anterior)
  PC->>L: HandleCameraCut(ângulo anterior)
```

A ordem é garantida pelos `AddTickPrerequisite` em `TDGCharacter.cpp` e `TDGLocomotionComponent.cpp`. Sem ela, o personagem usaria às vezes o input do quadro anterior.

## 1. Regras puras (comece aqui)

São funções e structs que recebem valores e devolvem valores. Dá para entendê-las com lápis e papel.

| Arquivo | Pergunta que responde |
|---|---|
| `Character/TDGMovementRules.h` | Que direção no mundo corresponde a esta tecla? O que acontece com ela em um corte? |
| `Camera/TDGZoneSelector.h` | Em qual câmera o jogador deve estar? |
| `Targeting/TDGTargetRules.h` | Quão bom é este objeto como alvo? |
| `Combat/TDGAttackState.h` | A arma já subiu? Este clique vira um golpe agora, depois ou nunca? |
| `Combat/TDGAimRules.h` | Qual alvo está do lado que o jogador pediu? |
| `Sound/TDGSoundRules.h` | Quanto sobra deste ruído no ouvido de alguém? |
| `Sound/TDGSoundPath.h` | Por quais portas o som chega mais inteiro? |
| `Sound/TDGStepCycle.h` | Em que ponto do passo o corpo está? Este pedaço de caminhada faz ruído? |
| `Enemy/TDGEvidence.h` | Quanto esta lembrança ainda vale? |
| `Enemy/TDGEnemyRules.h` | O que a criatura faz agora? |
| `Prototype/TDGDialMotion.h` | Onde estão o disco e o dedo agora? Quantos estalos já passaram? |
| `Inventory/TDGInventoryState.h` | Esta troca, esta soma ou esta combinação pode acontecer? |
| `Health/TDGHealthRules.h` | Com esta vida, qual é a condição? |
| `UI/TDGMenuRules.h` | O que esta tecla pede em um menu? Qual é o próximo da lista? |

Leia cada uma junto com o teste correspondente em `Tests/`. Os testes descrevem o comportamento em frases.

**Experimente:** mude o ângulo de 60° para 30° no teste `CutLatch` e veja qual frase deixa de valer.

## 2. Movimento

`Character/TDGLocomotionComponent.cpp`, função `TickComponent`. É a única com a diferença entre tanque e relativo à câmera.

- **Tanque:** o componente gira o corpo e empurra para a frente dele. O ângulo da câmera nem é lido.
- **Relativo:** converte o input pela câmera e deixa o CharacterMovement virar o corpo (`bOrientRotationToMovement`).

**Por que um componente, e não o personagem?** O personagem vai ganhar combate, ferimentos e inventário. Se cada um morar na mesma classe, qualquer mudança pode quebrar as outras.

## 3. Câmera

1. `Camera/TDGCameraZone.cpp`: só avisa entrada e saída. A caixa de saída é maior que a de entrada, e essa folga impede a oscilação na linha.
2. `Camera/TDGCameraDirectorComponent.cpp`: decide e troca. `UpdateActiveZone` é o coração.

**Detalhe que costuma confundir:** o personagem nasce **antes** de ter um controller, então a zona em que ele nasce não acha a quem avisar. `HandlePawnChanged` recupera isso.

## 4. Input

`Player/TDGPlayerController.cpp`. As teclas ficam no asset `IMC_Prototype`, não no código. O controller só conhece ações: "mover", "correr", "interagir".

## 5. Interação

`Interaction/TDGInteractable.h` é o contrato e `TDGInteractionComponent.cpp` escolhe o alvo. Procure por "câmera" nesses arquivos: aparece só em comentários. É isso que faz a mesma porta servir a qualquer câmera.

## 6. Combate

`Combat/TDGCombatComponent.cpp`. Leia nesta ordem:

1. `SetAiming`: ergue a arma, prende os pés e, no modo de trava, escolhe o alvo.
2. `SetAimPoint`: recebe o ponto do mundo sob o cursor e guarda só o **desvio** em relação à frente do corpo, já limitado por `TDGAimRules::LimitAim`. Por guardar o desvio, e não o ponto, a mira acompanha o corpo quando as teclas o viram.
3. `Attack` e `ReleaseAttack`: o tiro sai ao apertar; a facada, ao soltar, porque só então dá para saber se foi um toque ou uma carga.
4. `TickComponent`: avança o relógio de `FTDGAttackState`, conta a carga e, na trava, mantém o corpo virado para o alvo.
5. `Strike` e `TraceAttack`: um traçado a partir do corpo, dano no que ele encontrar e o aviso `OnAttack`. O laser usa o mesmo `TraceAttack`, então nunca mostra uma coisa e faz outra.

Tiro e facadas passam pelo mesmo caminho. O que muda é o Data Asset: as facadas têm alcance curto, raio e um atraso antes do golpe, e a forte tem carga e empurrão.

O combate não sabe que existe câmera: procure por "Camera/" nos includes de `Combat/` e não vai achar nenhum. Quem conhece a tela é o controller: `ATDGPlayerController::UpdateAimCursor` converte o mouse em um ponto do mundo. Em B, o "lado da tela" das teclas chega pronto do locomotion, que já converteu o direcional.

**Experimente:** no componente `Combat` de `BP_PrototypeCharacter`, troque `Aim Side Limit` de 15 para 45 e jogue. Depois veja qual frase do teste `CursorOnlyAdjusts` descreve o limite.

## 7. Visual

1. `Visual/TDGPixelSize.h`: uma linha de conta. Leia com o teste `PixelsKeepOneSize`, que a confere em cinco tamanhos de tela.
2. `Visual/TDGVisualStyle.h`: os cinco números de um estilo.
3. `Visual/TDGVisualStyleActor.cpp`: `ApplyParameters` escreve na coleção que os materiais leem, e `ApplyResolution` escolhe o tamanho do pixel.

O resto está nos materiais, em `Content/TDG/Materials/`. Abra nesta ordem: `MF_VertexSnap` (tremor), `MF_AffineUV` (distorção), `M_PSX` (junta os dois) e `M_PostPSX` (cores e pontilhado).

**Experimente:** com o jogo na rua, abra o console, na tecla à esquerda do `1`, e digite `r.ScreenPercentage 100`. O pixel some e o resto do estilo continua, porque são peças separadas.

## 8. Protótipo (descartável)

Tudo em `Prototype/` será apagado ou refeito. Nada fora dessa pasta pode incluir arquivos dela. A diferença inteira entre A e B cabe em `ATDGPrototypeController::ApplySetup`: é a linha que escolhe o esquema de movimento. A outra escolhe a mira.

## 9. Som

Siga um passo do jogador até o ouvido da criatura:

1. `Sound/TDGFootstepComponent.cpp`, `TickComponent`: avança o passo com a distância andada e faz um ruído quando o pé encosta.
2. `Sound/TDGSoundSubsystem.cpp`, `MakeNoise`: avisa o áudio e o registro, que podem saber o lugar exato, e julga o ruído para cada ouvinte.
3. `Measure`: pede o menor caminho a `TDGSoundPath::Find` e junta as parcelas da conta em `FTDGSoundSum`.
4. `Judge`: se sobrou margem, monta o `FTDGHeardNoise`. **É aqui que o lugar exato vira um lugar aproximado e o autor some.**
5. `Sound/TDGEarComponent.cpp`, `MakeCue`: a mesma conta, agora para o fone de quem joga.

**A chuva usa a mesma conta.** Leia `Weather/TDGWeatherActor.cpp` de cima para baixo: `SetRaining` liga uma fonte de som na rua, e `StrikeLightning`, `StartThunder` e `StopThunder` se chamam em fila, cada um agendando o próximo. O que ela encobre em cada cômodo sai de `GetBackground`, em `TDGSoundSubsystem.cpp`, que mede o caminho da rua até ali.

**Experimente:** em `DA_Noise`, mude o alcance de `RunStep` de 12 para 6, jogue com o painel aberto (`P`) e veja a conta mudar. Depois aperte `C` e compare o último número da conta com a janela aberta e fechada.

## 10. Criatura

Leia `Enemy/TDGEnemyController.cpp` nesta ordem:

1. `HearNoise`: guarda o indício e resolve se vale trocar o que ela está seguindo.
2. `Follow` e `Decide`: descrevem a situação e perguntam o próximo estado a `TDGEnemyRules::NextState`.
3. `Enter`: o que cada estado faz ao começar. É a melhor função para entender o comportamento inteiro.
4. `Feel`, `Touch` e `Strike`: o tato. A folga do primeiro encontrão e o golpe estão aqui.
5. `GoToTarget` e `HandleArrival`: parar na porta, entrar, procurar em três pontos.
6. `HandleDoor` e `HandleMoveEnd`: portas fechadas e caminhos bloqueados.

`Enemy/TDGEvidence.cpp` é a memória. `Enemy/TDGEnemy.cpp` é o corpo, e só ele toca no mundo físico.

**O detalhe que costuma confundir:** a Unreal responde na hora quando a criatura já está no destino. Sem o quadro de espera em `OnMoveCompleted`, uma chegada chamaria a outra dentro da mesma função.

**Experimente:** digite `TDG.Seed 12` no console, aperte `R` e jogue. Repita com a mesma semente: ela começa no mesmo lugar e faz a mesma ronda, até você fazer algo diferente.

O protótipo junta tudo em `Prototype/TDGPrototypeMatch.cpp`: ganhar, ser pego, recomeçar e escolher o clima. `Prototype/TDGMatchRecorder.cpp` só assiste e anota, com os avisos que as outras peças já dão. Nenhuma regra depende dele.

## 11. Telefone

Siga uma ligação, da tecla ao ouvido da criatura:

1. `Prototype/TDGDialMotion.h`: a regra do disco. `Press` põe um número na fila, e `Advance` diz o ângulo, o lugar do dedo e quantos estalos aconteceram. Não há animação: a mão e o som leem esta conta.
2. `Prototype/TDGPrototypePayphone.cpp`: `Interact` e `Leave` chamam `SetInUse`, que liga e desliga tudo o que só vale com o fone na mão. `Tick` pergunta à regra e move as peças.
3. `Prototype/TDGPhoneCallComponent.cpp`: em que pé está a ligação. Recebe o número pronto.
4. `Prototype/TDGPrototypeRoomPhone.cpp`: toca, percebe que alguém chegou e derruba o fone.
5. `Sound/TDGPortalComponent.cpp`, `Connect`: une os dois fones. **Para o som, uma linha aberta é uma porta com um lado na rua e o outro na sala.** É por isso que a criatura ouve quem está no orelhão sem nenhuma regra nova.

**O detalhe que costuma confundir:** as teclas. Com o fone na mão, `IMC_Phone` entra por cima de `IMC_Prototype`, e `WASD` larga o fone em vez de andar. Quem chega correndo não o larga na mesma hora, porque a Unreal ignora as teclas que já estavam apertadas até alguém soltá-las. Recomeçar com o fone na mão também não deixa nada preso: a lista de contextos fica no controller, e cada partida cria um novo.

**Experimente:** em `BP_Payphone`, abra `Pace` e mude `Return Speed` de 300 para 600 e disque. O disco volta na metade do tempo, e os estalos acompanham sem mudar mais nada.

## 12. Corpo animado

Siga um passo, do chão à imagem:

1. `Sound/TDGStepCycle.h`: a regra inteira cabe em duas funções. `Walk` transforma distância em um número de 0 a 1 e diz se houve ruído. `Turn` faz o mesmo com o giro, em silêncio.
2. `Sound/TDGFootstepComponent.cpp`: `FindLength` escolhe o tamanho do passo pela velocidade. É o que faz a animação e o chão combinarem.
3. `Character/TDGBodyAnimInstance.cpp`: copia cinco números para a animação e suaviza os que mudariam de repente. Não sabe quais animações existem.
4. `ABP_Dummy`, em `Content/TDG/Prototypes/Dummy/`: abra o AnimGraph no editor. São seis caixas, cada uma com um comentário, lidas da esquerda para a direita.

```mermaid
flowchart LR
  Idle[Parado] --> Move{Moving}
  Gait[Mistura dos passos: Stride e StepPhase] --> Move
  Move --> Layer{Aiming: do tronco para cima}
  Aim[Pose de mira] --> Layer
  Layer --> Turn[Giro do tronco: AimTurn] --> Out[Pose final]
```

**O detalhe que costuma confundir:** a animação de andar não toca. Ninguém aperta "play": o Blueprint pede a pose do ponto 0,37 do passo, e no quadro seguinte a do ponto 0,41. Parado, o número não muda, e o pé também não.

**Experimente:** em `BP_PrototypeCharacter`, no componente `Footsteps`, mude `Length` do segundo passo de 75 para 50 e ande. O boneco passa a andar agachado, com os pés firmes: quem escolhe a animação é o tamanho do passo, e não a velocidade. Desfaça depois: com passos mais curtos, a criatura ouviria mais passos por metro.

## 13. Fundação

São cerca de 8 mil linhas. Não leia todas: siga três caminhos.

**Um item, do chão à tela**

1. `Environment/TDGWorldItem.cpp`, `HandleInteraction`: pede espaço ao inventário e só some do mapa se couber. Devolve a frase, sem saber quem a mostra.
2. `Inventory/TDGInventoryState.cpp`: a regra. Repare que toda função trabalha em uma cópia e troca no fim. **É por isso que nada se perde pela metade.**
3. `UI/TDGInterfaceComponent.cpp`, de `ShowResult` a `GiveControlsBack`: o único lugar que pausa o jogo, solta o mouse e devolve as teclas.
4. `UI/TDGInventoryScreen.cpp`, `FindCommands`: os comandos saem da ficha do item. Não há lista de permissões.

**Um registro, do relógio ao disco**

1. `Environment/TDGCheckpoint.cpp`: pode registrar agora? Onde o jogador volta?
2. `Persistence/TDGSaveSubsystem.cpp`, `SaveAt`: junta tudo, confere e grava. `Load` faz o contrário: reabre o mapa e guarda o que falta aplicar.
3. `Persistence/TDGWorldStateSubsystem.cpp`: cada objeto com ID entrega e recebe números com nome.
4. `Persistence/TDGSaveFile.cpp`: os dois arquivos. Nunca grava em cima do mais novo.

**Um puzzle, da foto à chave**

1. `Puzzles/TDGPuzzleComponent.cpp`, `Submit`: recebe a resposta inteira e diz se está certa.
2. `Environment/TDGLockComponent.cpp`, `Try`: por que não abre. O dono pergunta antes de se mexer.
3. `Environment/TDGDrawer.cpp` e `TDGOpening.cpp`: usam a mesma tranca, e cada um se move do seu jeito.
4. `Encounter/TDGEncounter.cpp`, à parte: o que acontece quando ela pega alguém.

**O detalhe que costuma confundir:** ao carregar, o estado chega **depois** do `BeginPlay` de todos e **antes** do primeiro quadro. Um objeto não pode decidir nada no `BeginPlay` como se já soubesse se foi usado. Quem precisa esperar escuta `OnReady`, do estado do mundo.

**Experimente:** em `BP_FoundationDoor`, na porta do arquivo, troque `State` de `Trancada` para `Livre` e jogue. A criatura passa a fazer ronda lá dentro sem nenhuma outra mudança. Depois desfaça.

## Onde mexer para

| Quero | Vou em |
|---|---|
| Mudar velocidade, giro andando ou giro mirando (`Aim Turn Rate`) | Asset `DA_Locomotion`, sem recompilar |
| Mudar uma tecla | Asset `IMC_Prototype` |
| Criar uma zona de câmera | Arraste `TDGCameraZone` para o mapa, ajuste `Extent` e escolha a `Camera` |
| Criar um objeto interativo | Classe filha de `ATDGInteractableActor` que escreva `HandleInteraction`. `ATDGExaminable` é o exemplo mais curto |
| Criar item, papel, porta trancada, gaveta, puzzle ou ponto de registro | Nada de código: [Montar uma fase](GAMEPLAY_SYSTEMS.md#montar-uma-fase-com-estas-peças) |
| Mudar a aparência de uma tela | `WBP_*`, em `Content/TDG/UI/`. As regras estão em [ART_PIPELINE](ART_PIPELINE.md#interface) |
| Mudar quanto custa ser pego | Asset `DA_Capture`, sem recompilar |
| Mudar quanto a gaze cura | `Healing` em `DA_Item_Gauze` |
| Mudar uma tecla da fundação | Asset `IMC_Foundation` |
| Mudar os textos de objetivo e o final | Ator `Objetivo`, no mapa da fundação |
| Mudar dano, alcance, cadência, tempo de carga ou empurrão | Assets `DA_Pistol`, `DA_Knife` e `DA_KnifeHeavy`, sem recompilar |
| Mudar o quanto o mouse desvia a mira, o ângulo da trava ou o tempo de erguer a arma | Componente `Combat` em `BP_PrototypeCharacter` |
| Mudar a velocidade do cursor da mira | `Aim Cursor Speed` em `BP_PrototypeController` |
| Mudar a vida dos alvos, a altura do pescoço ou o dano na cabeça | `BP_PrototypeTarget`. O alvo que avança tem vida própria no mapa |
| Mudar o tamanho do pixel, as cores, o tremor ou a distorção | Assets `DA_Style_PS1`, `DA_Style_Soft` e `DA_Style_Clean`, sem recompilar |
| Escolher com que estilo um mapa começa | `Style` no ator `Estilo_Visual` do mapa |
| Criar uma superfície nova | Instância de `M_PSX`. Ver [ART_PIPELINE](ART_PIPELINE.md) |
| Mudar a garoa | `MI_RainNear`, `MI_RainMid` e `MI_RainFar`: `Intensity`, `TilingU/V` e `SpeedV`. Velocidade positiva cai |
| Mudar alcance ou ângulo da interação | Componente `Interaction` em `BP_PrototypeCharacter` |
| Mudar o alcance ou o áudio de um ruído | Asset `DA_Noise`, sem recompilar |
| Trocar o corpo ou as animações do jogador | Componente `Mesh` em `BP_PrototypeCharacter` e em `BP_CreaturePlayer`. As regras estão em [ART_PIPELINE](ART_PIPELINE.md#personagens) |
| Mudar como as animações se misturam | `ABP_Dummy` e `BS_Dummy_Gait`, sem recompilar |
| Fazer uma porta se fechar sozinha, ou mudar o tempo | `Spring Seconds` na porta, no mapa da criatura. Zero é sem mola |
| Mudar velocidades, audição, folga, aviso ou memória da criatura | Asset `DA_Creature`, sem recompilar |
| Mudar o quanto a chuva e o trovão encobrem | `Rain` e `Thunder` em `DA_Noise`, sem recompilar |
| Mudar o intervalo dos trovões, o tempo do aviso ou o clarão | Ator `Clima`, no mapa da criatura |
| Mudar a velocidade do disco e da mão | `Pace` em `BP_Payphone` |
| Mudar quantas vezes um telefone toca, ou a que distância ela derruba o fone | `Rings` e `Notice Radius` em `BP_RoomPhone` |
| Mudar um ramal ou o texto do bilhete | `Telefone_Recepcao`, `Telefone_Servico` e `Bilhete_Ramais`, no mapa do telefone. Um teste confere se combinam |
| Mudar a frase do objetivo | `Objective` e `Return Objective` no ator da partida, no mapa |
| Criar uma sala | Arraste `TDGRoomVolume` para o mapa e ajuste a caixa. Ela deve encostar nas vizinhas |
| Ligar duas salas | `BP_Opening_Door`, `BP_Opening_Window` ou, em um vão sem porta, `TDGPassage` |
| Saber por que a criatura fez algo | Painel (`P`) ou as linhas `Criatura;` do log |

## O que estudar em cada passo

| Passo | Conceito |
|---|---|
| 1 | Produto escalar, `FRotator` e ângulos que passam de 180° para -180° |
| 2 | Ordem de Tick, rotação de controle e rotação do ator |
| 3 | Eventos de overlap, View Target, tempo de vida de atores e `TWeakObjectPtr` |
| 4 | Input Action, Mapping Context, Triggers e Modifiers |
| 5 | Interfaces em C++ na Unreal, canais de colisão e line trace |
| 6 | Máquina de estados, sweep com raio, `TakeDamage`, delegates com vários ouvintes e projeção de um ponto 3D na tela |
| 7 | Espaço de recorte (clip space) e a divisão por W, interpolação com e sem perspectiva, pontilhado ordenado (matriz de Bayer), ordem do pós-processamento |
| 9 | Grafos e Dijkstra, subsistemas da Unreal, escala de volume e filtro passa-baixa |
| 10 | Máquina de estados, malha de navegação, timers, sorteio com semente |
| 11 | Contextos de input com prioridade, movimento por regra em vez de animação, o que some e o que fica quando o mapa recomeça |
| 12 | Esqueleto e pesos, Blend Space, Layered Blend per Bone, animação pela distância (distance matching), interpolação de rotações (slerp) |
| 13 | Data Assets e Asset Manager, `SaveGame`, ordem de criação do mundo, UMG e foco de teclado, `SceneCapture2D`, soma de conferência (CRC) |
