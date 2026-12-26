# Arquitetura técnica

## Estado atual

**Implementado na Fase 1:** movimento, câmera por zonas e interação de teste, no mapa `L_Prototype_Camera`. **Na Fase 2b:** mira, disparo e faca de teste. As duas aguardam playtest. **Na Fase 3:** estilo visual, material-base e a rua `L_Prototype_Street`, aguardando aprovação da equipe. **Na Fase 2c:** som por salas, chuva e uma criatura que caça pelo ouvido, no mapa `L_Prototype_Creature`, aguardando o teste com jogadores. **Na Fase 2d:** um telefone de disco que atrai a criatura, no mapa `L_Prototype_Phone`, aceito pelo desenvolvedor. **Antes do M3:** um boneco animado no lugar da cápsula do jogador, aceito pelo desenvolvedor. **Na fundação:** inventário, documentos, inspeção, vida, save, puzzles e trancas, juntos no mapa `L_Prototype_Foundation`, aguardando a primeira partida. A câmera fixa está confirmada. Falta escolher entre os controles A e B ([D-010](DECISIONS.md)).

Para entender o código, comece pelo [guia de leitura](CODE_GUIDE.md).

## Princípios

- Proporcional a uma equipe pequena: um módulo, componentes simples, sem frameworks.
- C++ define regras e contratos. Blueprints derivados configuram valores, malhas, sons e apresentação.
- Uma abstração só entra quando dois casos reais precisam dela.
- Comunicação por eventos (delegates) quando o emissor não deve conhecer quem escuta; chamada direta quando deve.

## Ideia central: movimento e câmera separados

O movimento recebe um ângulo de visão, sem saber de que câmera ele veio. Por isso os dois esquemas de controle usam a mesma câmera, as mesmas portas e o mesmo combate, e a terceira pessoa pôde entrar para comparação e sair sem que o resto mudasse.

| Opção | Movimento | Câmera |
|---|---|---|
| A | Tanque | Fixa por zonas |
| B | Relativo à câmera | Fixa por zonas |

## Classes

```mermaid
flowchart LR
  Input[Enhanced Input] --> PC[ATDGPlayerController]
  PC -- intenção e ângulo da visão --> Loco[UTDGLocomotionComponent]
  Loco --> CMC[CharacterMovement]
  Zone[ATDGCameraZone] -- entrou / saiu --> Dir[UTDGCameraDirectorComponent]
  Dir -- OnCameraCut --> PC
  Dir --> VT[View Target]
  PC -- mirar, atacar, ponto sob o cursor --> Combat[UTDGCombatComponent]
  Combat -- parar e virar o corpo --> Loco
  Combat -- dano --> Target[Alvo: ITDGCombatTarget]
  Combat -. OnAttack .-> HUD
  PC -- interagir --> Int[UTDGInteractionComponent]
  Int -- ITDGInteractable --> Obj[Porta ou objeto]
  HUD[ATDGPrototypeHUD] -. lê o alvo .-> Int
```

| Peça | Vive em | Responsabilidade | Não faz |
|---|---|---|---|
| `ATDGPlayerController` | n/a | Traduz input em intenção; repassa o corte ao personagem; converte o cursor da mira em um ponto do mundo | Mover o personagem ou decidir até onde a mira vai |
| `UTDGLocomotionComponent` | Personagem | Intenção + ângulo da visão → movimento e rotação | Conhecer câmeras concretas |
| `UTDGCameraDirectorComponent` | Controller | Escolhe a câmera ativa, entre as zonas ou em um close; emite `OnCameraCut` | Ler input |
| `ATDGCameraZone` | Mapa | Volume com câmera associada e prioridade | Decidir a troca sozinho |
| `UTDGCombatComponent` | Personagem | Estados da arma, limite da mira, escolha de alvo na trava, golpe e dano; avisa por `OnAttack` | Saber qual câmera está ativa |
| `UTDGWeaponConfig` | Data Asset | Números de um ataque: dano, alcance, raio, tempos, carga e empurrão | Ter lógica |
| `ITDGCombatTarget` | Alvos | Ainda pode ser alvo? Como reage a um empurrão? | Receber dano: isso é `TakeDamage`, da Unreal, que também diz ao alvo onde o golpe bateu |
| `UTDGInteractionComponent` | Personagem | Seleciona o alvo por distância e direção do personagem | Usar o centro da tela |
| `ITDGInteractable` | Objetos | Pode interagir? Qual texto? Execute | Conhecer o jogador concreto |
| `UTDGVisualStyle` | Data Asset | Números de um estilo: linhas, cores, pontilhado, tremor e distorção | Ter lógica |
| `ATDGVisualStyleActor` | Mapa, um por mapa | Leva os números do estilo à resolução e aos materiais | Conhecer objetos, câmeras ou o jogador |
| `UTDGSoundSubsystem` | Mundo | Recebe cada ruído, faz a conta e entrega um indício a quem ouviu | Dizer quem fez o ruído |
| `ATDGRoomVolume`, `UTDGPortalComponent` | Mapa | Marcam as salas e o que as liga; a abertura guarda quanto tira do som | Conhecer portas concretas |
| `UTDGFootstepComponent` | Quem anda | Transforma distância andada em ponto do passo e em ruído | Decidir o alcance: isso é da tabela `UTDGNoiseConfig` |
| `UTDGBodyAnimInstance` | Malha do personagem | Leva à animação o ponto e o tamanho do passo e a direção da mira | Escolher animações: isso é do Animation Blueprint |
| `UTDGEarComponent` | Quem joga | Toca cada ruído com o volume da mesma conta | Usar a distância até a câmera |
| `ATDGEnemyController` | Criatura | Lembra, escolhe o que seguir e manda o corpo andar | Saber onde o jogador está |
| `ATDGEnemy` | Mapa | Corpo: anda, esbarra em portas, grita e sente quem está ao alcance | Decidir |
| `ATDGWeatherActor` | Mapa, um por mapa | Liga a chuva e os trovões no sistema de som e faz o clarão | Conhecer a criatura ou o jogador |
| `ATDGPrototypePayphone` | Mapa do telefone | Junta disco, mão, close e teclas enquanto alguém usa o orelhão | Decidir em que pé está a ligação |
| `UTDGPhoneCallComponent` | Orelhão | Em que pé está a ligação e que tom se ouve no fone | Conhecer disco, mão ou teclas |
| `ATDGPrototypeRoomPhone` | Mapa do telefone | Toca, percebe que alguém chegou e cai do gancho | Saber quem ligou ou quem chegou |

**Da fundação:**

| Peça | Vive em | Responsabilidade | Não faz |
|---|---|---|---|
| `UTDGInterfaceComponent` | Controller | Único dono da tela: abre e fecha, pausa, prende e devolve os controles | Conhecer regra de item, vida ou save |
| `UTDGScreen` e filhas | Tela | O que mostrar e o que cada tecla faz | Desenhar: isso é do Widget Blueprint |
| `UTDGInventoryComponent` | Personagem | O que o jogador leva, em 8 espaços. Avisa quando muda | Guardar papéis |
| `UTDGDocumentsComponent` | Personagem | Papéis, anotações e o que já foi lido | Saber de onde vieram |
| `UTDGItemDefinition`, `UTDGDocumentDefinition`, `UTDGItemRecipe` | Data Asset | O que nunca muda em um item, papel ou receita | Guardar quantidade ou estado |
| `ATDGInteractableActor` | Mapa | Base de tudo que se usa: devolve o resultado, avisa o Blueprint, some e volta com o save | Mostrar texto |
| `UTDGHealthComponent` | Personagem | Vida, condição e estar preso | Saber o que feriu |
| `ATDGEncounter` | Mapa, um por mapa | O único que conhece a criatura e a vida. Decide o que ser pego causa | Mudar percepção ou velocidade |
| `UTDGPuzzleComponent` | Porta, gaveta ou outro | Recebe uma resposta inteira e diz se está certa | Recolher a resposta |
| `UTDGLockComponent` | Porta ou gaveta | Diz se abre, por que não e o que a solta | Mover a folha |
| `UTDGPersistentComponent` | Cada objeto que muda | O ID gravado no mapa | Decidir o que guardar: isso é do dono |
| `UTDGWorldStateSubsystem` | Mundo | Junta e devolve o estado dos objetos deste mapa | Gravar em disco |
| `UTDGSaveSubsystem` | Jogo inteiro | Registro, continuação e troca de mapa | Conhecer cada tipo de objeto |
| `ATDGGoal` | Mapa | Onde a busca termina e com que texto | Guardar se ela terminou: pergunta aos documentos |

O GameMode apenas define classes padrão. Regras de porta, dano ou pista nunca ficam nele.

**Regras sem mundo.** `TDGMovementRules.h`, `TDGZoneSelector.h`, `TDGTargetRules.h`, `TDGAttackState.h`, `TDGAimRules.h`, `TDGFrame.h`, `TDGPixelSize.h`, `TDGSoundRules.h`, `TDGSoundPath.h`, `TDGStepCycle.h`, `TDGEvidence.h`, `TDGEnemyRules.h`, `TDGDialMotion.h`, `TDGHealthRules.h`, `TDGInventoryState.h` e `TDGMenuRules.h` recebem valores e devolvem valores. Os componentes só fazem a ligação com a Unreal. Isso permite testar a regra sem abrir mapa.

**Dependência proibida.** Nada fora de `Prototype/` inclui arquivos de `Prototype/`. Essa pasta será apagada. Do mesmo modo, `Combat/` não inclui nada de `Camera/` nem de `Player/` ([D-009](DECISIONS.md)). `Sound/` não inclui nenhuma outra pasta do jogo, e `Enemy/` e `Weather/` só incluem `Sound/` ([D-020](DECISIONS.md#d-020-indício-sem-autor)). As pastas da fundação também têm cada uma a sua lista, e nenhuma conhece `UI/`: quem precisa de tela devolve um resultado, e a interface o mostra. O teste `Architecture.FoldersStayApart` confere todas.

### Por que a câmera fica no controller

A visão pertence ao jogador, não ao corpo. Se o personagem fosse dono da câmera, como no Third Person Template, trocar de perspectiva exigiria alterar o personagem e tudo que depende dele.

### Por que a interação parte do personagem

Com câmera fixa, o centro da tela não indica para onde o personagem olha. Selecionar por distância e direção do corpo funciona igual com qualquer câmera ou controle, e a mesma porta serve a todos.

### Por que o combate não conhece a câmera

A base da mira é a frente do **corpo**. O cursor só a desvia, e quem entende de tela é o controller:

1. O controller soma o movimento do mouse à posição do cursor no quadro e acha o que está ali: um alvo ou, fora dele, um ponto na altura da arma.
2. Entrega esse ponto do mundo ao combate, por `SetAimPoint`.
3. O combate o limita ao cone em volta da frente do corpo e guarda o desvio.

O cursor não aparece na tela nem tem posição própria. Ele é um ponto do laser visto pela câmera, então acompanha o corpo quando as teclas o viram e nunca fica esquecido atrás do personagem.

Na trava automática a câmera nem entra na conta. Quando o jogador pede outro alvo, o lado pedido vem do locomotion como uma direção no mundo: ele já converteu o direcional, pelo corpo em A ou pela tela em B. O golpe sai do corpo e para no primeiro obstáculo.

A ordem em cada quadro é controller, combate, locomotion e CharacterMovement. Assim o corpo vira para o alvo no mesmo quadro em que ele foi escolhido.

### Por que a criatura não conhece o jogador

No código, a posição do jogador está sempre a uma chamada de distância, e um atalho no fim do prazo estragaria o jogo sem ninguém notar. Por isso o som apaga o autor antes de entregar o indício, e um teste reprova se `Enemy/` incluir as pastas do jogador ou da câmera, ou usar o que dá o lugar exato de um ruído. Ela só acha alguém encostando nele. As peças e o caminho de um ruído estão em [AI/ARCHITECTURE](AI/ARCHITECTURE.md).

### Por que a animação segue o passo

O pé que encosta no chão interessa a dois: à imagem e à criatura, que ouve. O caminho mais comum na Unreal é pôr um aviso dentro da animação, e o ruído sair dele. Aqui é o contrário ([D-027](DECISIONS.md#d-027-o-passo-manda-na-animação-e-no-ruído)): uma regra do jogo conta o passo pela distância andada, faz o ruído e diz à animação em que ponto está.

```mermaid
flowchart LR
  Move[CharacterMovement] -- distância andada --> Feet[UTDGFootstepComponent]
  Feet -- o pé encostou --> Sound[UTDGSoundSubsystem]
  Feet -- ponto e tamanho do passo --> Anim[UTDGBodyAnimInstance]
  Combat[UTDGCombatComponent] -- direção da mira --> Anim
  Anim -- cinco números --> ABP[Animation Blueprint: mistura as animações]
```

- **O pé não desliza,** porque a animação avança com a distância, e não com o tempo.
- **Trocar uma animação não muda o que a criatura ouve.** O robô também joga sem imagem nenhuma, e o ruído é o mesmo.
- **A ordem em cada quadro** é movimento, passos e malha. O corpo mostra o passo do mesmo quadro.

A mira continua saindo do eixo do corpo. O boneco só gira o tronco para a arma acompanhar o laser.

### Por que a linha telefônica é uma abertura

A conta do som já sabe passar por portas. Uma linha aberta é mais uma passagem entre dois cômodos, só que com as pontas longe uma da outra: o som entra por um fone e sai no outro, com perda de 2 m.

Com isso, a criatura não precisou de nenhuma regra para a linha. Só o toque entrou na lista de barulhos com que ela se acostuma. Quem está no orelhão ouve a sala dela, ela ouve os passos na calçada, e a chuva da rua entra na sala pelo fone. E quem decide o que passa é a mesma conta de sempre.

```mermaid
flowchart LR
  Keys[Teclas do telefone] --> Pay[ATDGPrototypePayphone]
  Pay <-- números, ângulo e estalos --> Motion[FTDGDialMotion]
  Pay -- quatro números --> Call[UTDGPhoneCallComponent]
  Call -- tocar ou parar --> Room[ATDGPrototypeRoomPhone]
  Room -- toque --> Sound[UTDGSoundSubsystem]
  Sound -- indício --> Enemy[Criatura]
  Room -. alguém derrubou o fone .-> Call
  Call -- une os dois fones --> Sound
```

## Fluxo de uma interação

```mermaid
flowchart LR
  Key[Tecla E] --> Int[UTDGInteractionComponent]
  Int -- Interact --> Obj[Porta, gaveta, papel ou item]
  Obj -- FTDGInteractionResult --> Int
  Int -- OnInteracted --> UI[UTDGInterfaceComponent]
  UI -- frase --> Hud[Aviso na tela]
  UI -- documento, objeto ou puzzle --> Screen[Tela que se abre]
```

1. O objeto faz o que tem a fazer e devolve se deu certo, a frase e o que mostrar. Ele não sabe que existe tela.
2. A interface escolhe a tela pelo tipo do que recebeu. Se o jogador está preso ou no telefone, nada abre.
3. Usar um item no objeto à frente, pelo inventário, devolve o mesmo tipo de resultado.

## Fluxo do save

```mermaid
flowchart LR
  Clock[ATDGCheckpoint] --> Save[UTDGSaveSubsystem]
  Save -- junta --> World[UTDGWorldStateSubsystem]
  World -- SaveState --> Objects[Objetos com ID]
  Save -- junta --> Body[Vida, itens e documentos]
  Save --> File[Arquivo A ou B, com ordem e conferência]
```

- **Ao registrar,** cada objeto entrega números com nome, e o personagem entrega vida, itens e papéis. O arquivo mais novo não é tocado: a gravação vai para o outro.
- **Ao carregar,** o mapa reabre do zero. Depois que todos os objetos nasceram, e antes do primeiro quadro, cada um recebe de volta os próprios números, sem som e sem animação.
- **O que não existe mais** fica de fora, com um aviso no log, e o resto entra. Um objeto novo no mapa começa como foi posto. Assim, mudar o mapa entre duas versões não quebra um save.

## Fluxo de uma captura

```mermaid
flowchart LR
  Enemy[Criatura] -- OnCaught --> Enc[ATDGEncounter]
  Enc -- dano e preso --> Health[UTDGHealthComponent]
  Enc -- LetGo --> Enemy
  Health -- sem vida --> Enc
  Enc -- volta ao registro --> Save[UTDGSaveSubsystem]
```

A criatura só agarra e avisa. Quanto custa, por quanto tempo ela segura e o que acontece no fim estão em `DA_Capture`.

## Fluxo de uma troca de câmera

1. O personagem entra em uma `ATDGCameraZone`, que avisa o diretor.
2. O diretor compara prioridades. A zona atual continua ativa enquanto o jogador estiver nela, salvo entrada em zona de prioridade maior.
3. Se houver troca, muda o View Target, descarta o histórico dos efeitos temporais e emite `OnCameraCut`.
4. O locomotion mantém a direção antiga enquanto a tecla seguir pressionada, e adota a nova quando ela for solta ou a direção mudar mais de 60° (`CutReleaseAngle` em `DA_Locomotion`).

A regra 2 evita que a imagem pisque na fronteira. A regra 4 evita que o personagem dê meia-volta sozinho após um corte.

Cada zona tem duas caixas: a de saída é 30 cm maior que a de entrada. Sem essa folga, uma zona dentro de outra, como a do interruptor, alternaria a câmera a cada passo em cima da linha.

## Recursos da Unreal

| Recurso | Decisão | Motivo |
|---|---|---|
| Actor Components, interface, delegates, Enhanced Input | Fase 1 | Necessários para a separação acima |
| Data Asset | Fase 1 | Velocidade e rotação ajustáveis sem recompilar |
| Gameplay Tags | Não | Nomes simples bastaram para estados e progresso. Reavaliar se surgirem hierarquias |
| UMG, Slate e regra própria de escala | Fundação | Telas que a equipe edita, com a letra em pixels inteiros ([D-029](DECISIONS.md#d-029-regras-em-c-e-telas-em-umg)) |
| Asset Manager | Fundação | Achar item e documento pelo `Id`, também no pacote |
| SaveGame e Subsystem de GameInstance | Fundação | Progressão e save precisam sobreviver à troca de mapa ([D-033](DECISIONS.md#d-033-save-em-dois-arquivos)) |
| SceneCapture2D | Fundação | Inspecionar um objeto fora do mapa. Só filma quando algo muda |
| Gameplay Ability System | Não | Duas armas e poucos estados cabem em componentes. Reavaliar se surgirem muitos efeitos combinados |
| Plugin Gameplay Cameras | Não | Marcado como experimental na 5.7 |
| AIController e malha de navegação | Fase 2c | Rota e desvio de parede prontos, sem plugin. Ajuste em [D-022](DECISIONS.md#d-022-navegação-e-portas-da-criatura) |
| Subsystem de mundo | Fase 2c e fundação | O som e o estado dos objetos precisam ser um só por mapa e sumir com ele |
| StateTree, Behavior Tree e audição nativa | Não | Comparados em [AI/ARCHITECTURE](AI/ARCHITECTURE.md#comparação-dos-modelos) |
| Vários módulos C++ | Não | Custo de manutenção sem ganho neste tamanho |

`Tick` só para o que é contínuo, como o movimento. Detecção de interação usa overlap ou timer.

## Organização do código

```
Source/TerraDaGaroa/
├── TerraDaGaroa.Build.cs
├── TerraDaGaroa.h / .cpp      # módulo e LogTDG
├── Player/                    # controller e input
├── Character/                 # personagem, movimento e números para a animação
├── Camera/                    # zonas, diretor e conversão entre mundo e quadro
├── Combat/                    # arma, estados, mira e contrato de alvo
├── Interaction/               # contrato, base dos objetos e seleção
├── Data/                      # ficha com ID e a busca por ela
├── Inventory/                 # itens, receitas e o que o jogador leva
├── Documents/                 # papéis, anotações e a coleção
├── Inspection/                # objeto que se olha de perto e as pistas nele
├── Health/                    # vida e condição
├── Encounter/                 # o que ser pego causa
├── Persistence/               # IDs, registro e os dois arquivos
├── Puzzles/                   # resposta, condições e consequência
├── Environment/               # portas, gavetas, trancas, relógio de ponto, itens no mapa e objetivo
├── UI/                        # telas e o único dono delas
├── Targeting/                 # pontuação de alvo, usada por interação e combate
├── Sound/                     # salas, aberturas, ruídos, passos e o ouvido do jogador
├── Enemy/                     # memória, estados e corpo da criatura
├── Weather/                   # chuva, relâmpago e trovão
├── Visual/                    # estilo visual e tamanho do pixel
├── Prototype/                 # descartável: boneco, TV, telefone, alvos, partida, HUD, playtest, medição
└── Tests/                     # testes de automação
```

Pastas por feature nascem junto com a primeira classe de cada uma. Os includes partem da raiz do módulo: `#include "Camera/TDGCameraZone.h"`.

## Renderização

Forward Rendering com luz dinâmica e shadow maps comuns, em DirectX 12 com SM6. Lumen, Virtual Shadow Maps, Substrate, antialiasing temporal e Ray Tracing estão desligados. Números, motivos e limites em [D-006](DECISIONS.md) e [D-005](DECISIONS.md).

### Estilo visual

```mermaid
flowchart LR
  Style[UTDGVisualStyle: PS1, Suave ou Limpo] --> Actor[ATDGVisualStyleActor]
  Actor -- tamanho do pixel --> Res[Resolução interna da engine]
  Actor --> MPC[MPC_VisualStyle]
  MPC -- cores e pontilhado --> Post[M_PostPSX, na imagem inteira]
  MPC -- tremor e distorção --> Base[M_PSX e M_Greybox, em cada objeto]
```

- **Pixel de tamanho inteiro.** A altura pedida (360) é aproximada para que cada pixel do jogo ocupe um número inteiro de pixels da tela. A conta está em `TDGPixelSize.h` e é refeita quando a janela muda.
- **Ordem na imagem.** Cores e pontilhado são aplicados na imagem pequena, depois do ajuste de tom e antes da ampliação. Assim cada ponto do pontilhado tem o tamanho de um pixel do jogo. A interface é desenhada depois, na resolução da tela.
- **Tremor.** O material encaixa cada vértice em uma grade de 240 linhas na tela. Só mexe na posição paralela à tela, nunca na profundidade, e não vale no desenho das sombras, que piscariam.
- **Distorção.** Mistura as coordenadas de textura certas com as do PS1, que ignoravam a perspectiva.
- **Coleção de parâmetros.** Os materiais leem `MPC_VisualStyle`. Trocar o estilo muda quatro números, e nenhum objeto precisa ser avisado. Fora do jogo os números são zero, então o editor mostra a arte sem efeito.

**A garoa pertence à câmera.** `BP_StreetCamera` carrega três planos de chuva, marcados para aparecer só para quem olha por ela. Trocar de câmera troca a garoa, sem código e sem `Tick`.

**Regra para iluminação:** no máximo quatro luzes dinâmicas com sombra alcançando o mesmo ponto. Desligue `Cast Shadows` nas luzes de preenchimento.

**Como repetir a medição:** [TESTING.md](TESTING.md#medição-de-desempenho).

## Riscos técnicos

- **Caminhos longos:** o Windows desta máquina limita caminhos a 260 caracteres. Mantenha nomes de pastas e assets curtos.
- **Binários em equipe:** `.uasset` e `.umap` não aceitam merge. Ver [AGENTS.md](../AGENTS.md#versionamento).
- **Save entre versões:** um item ou papel cujo `Id` mudou some ao carregar. Depois que alguém de fora tiver um save, `Id` não muda.

## Para estudar antes da Fase 1

Control Rotation e rotação do ator; View Target e PlayerCameraManager; contextos do Enhanced Input; canais de colisão e overlaps; delegates; tempo de vida de `UObject` e `UPROPERTY`.
