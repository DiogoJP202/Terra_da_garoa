# Guia de leitura do código

Para quem vai manter o projeto. Leia nesta ordem: cada passo usa apenas o que veio antes. Os commits da Fase 1 trazem as mesmas peças na ordem em que foram construídas: movimento, zonas, terceira pessoa, interação e playtest.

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
| `Interaction/TDGInteractionRules.h` | Quão bom é este objeto como alvo? |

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
3. `Camera/TDGFollowCamera.cpp`: terceira pessoa.

**Detalhe que costuma confundir:** o personagem nasce **antes** de ter um controller, então a zona em que ele nasce não acha a quem avisar. `HandlePawnChanged` recupera isso.

## 4. Input

`Player/TDGPlayerController.cpp`. As teclas ficam no asset `IMC_Prototype`, não no código. O controller só conhece ações: "mover", "correr", "interagir".

## 5. Interação

`Interaction/TDGInteractable.h` é o contrato e `TDGInteractionComponent.cpp` escolhe o alvo. Procure por "câmera" nesses arquivos: aparece só em comentários. É isso que faz a mesma porta servir às três opções.

## 6. Protótipo (descartável)

Tudo em `Prototype/` será apagado ou refeito. Nada fora dessa pasta pode incluir arquivos dela. A opção A, B ou C inteira cabe em `ATDGPrototypeController::ApplySetup`, porque é só a combinação de duas escolhas.

## Onde mexer para

| Quero | Vou em |
|---|---|
| Mudar velocidade, giro ou o ângulo da trava | Asset `DA_Locomotion`, sem recompilar |
| Mudar uma tecla | Asset `IMC_Prototype` |
| Criar uma zona de câmera | Arraste `TDGCameraZone` para o mapa, ajuste `Extent` e escolha a `Camera` |
| Criar um objeto interativo | Classe que implemente `ITDGInteractable`. Use `TDGPrototypeSwitch` como exemplo |
| Mudar alcance ou ângulo da interação | Componente `Interaction` em `BP_PrototypeCharacter` |

## O que estudar em cada passo

| Passo | Conceito |
|---|---|
| 1 | Produto escalar, `FRotator` e ângulos que passam de 180° para -180° |
| 2 | Ordem de Tick, rotação de controle e rotação do ator |
| 3 | Eventos de overlap, View Target, tempo de vida de atores e `TWeakObjectPtr` |
| 4 | Input Action, Mapping Context, Triggers e Modifiers |
| 5 | Interfaces em C++ na Unreal, canais de colisão e line trace |
