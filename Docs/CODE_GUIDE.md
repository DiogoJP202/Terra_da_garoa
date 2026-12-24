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

**Experimente:** com o jogo na rua, digite no console `r.ScreenPercentage 100`. O pixel some e o resto do estilo continua, porque são peças separadas.

## 8. Protótipo (descartável)

Tudo em `Prototype/` será apagado ou refeito. Nada fora dessa pasta pode incluir arquivos dela. A diferença inteira entre A e B cabe em `ATDGPrototypeController::ApplySetup`: é a linha que escolhe o esquema de movimento. A outra escolhe a mira.

## Onde mexer para

| Quero | Vou em |
|---|---|
| Mudar velocidade, giro andando ou giro mirando (`Aim Turn Rate`) | Asset `DA_Locomotion`, sem recompilar |
| Mudar uma tecla | Asset `IMC_Prototype` |
| Criar uma zona de câmera | Arraste `TDGCameraZone` para o mapa, ajuste `Extent` e escolha a `Camera` |
| Criar um objeto interativo | Classe que implemente `ITDGInteractable`. Use `TDGPrototypeSwitch` como exemplo |
| Mudar dano, alcance, cadência, tempo de carga ou empurrão | Assets `DA_Pistol`, `DA_Knife` e `DA_KnifeHeavy`, sem recompilar |
| Mudar o quanto o mouse desvia a mira, o ângulo da trava ou o tempo de erguer a arma | Componente `Combat` em `BP_PrototypeCharacter` |
| Mudar a velocidade do cursor da mira | `Aim Cursor Speed` em `BP_PrototypeController` |
| Mudar a vida dos alvos, a altura do pescoço ou o dano na cabeça | `BP_PrototypeTarget`. O alvo que avança tem vida própria no mapa |
| Mudar o tamanho do pixel, as cores, o tremor ou a distorção | Assets `DA_Style_PS1`, `DA_Style_Soft` e `DA_Style_Clean`, sem recompilar |
| Escolher com que estilo um mapa começa | `Style` no ator `Estilo_Visual` do mapa |
| Criar uma superfície nova | Instância de `M_PSX`. Ver [ART_PIPELINE](ART_PIPELINE.md) |
| Mudar a garoa | `MI_RainNear`, `MI_RainMid` e `MI_RainFar`: `Intensity`, `TilingU/V` e `SpeedV`. Velocidade positiva cai |
| Mudar alcance ou ângulo da interação | Componente `Interaction` em `BP_PrototypeCharacter` |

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
