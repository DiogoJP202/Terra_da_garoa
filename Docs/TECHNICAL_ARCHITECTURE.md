# Arquitetura técnica

## Estado atual

**Implementado na Fase 1:** movimento, câmera por zonas, câmera de terceira pessoa e interação de teste, no mapa `L_Prototype_Camera`. **Na Fase 2b:** mira, disparo e faca de teste. As duas aguardam playtest. A câmera fixa está confirmada, e a terceira pessoa, ainda descrita aqui, será removida. Falta escolher entre os controles A e B ([D-010](DECISIONS.md)).

Para entender o código, comece pelo [guia de leitura](CODE_GUIDE.md).

## Princípios

- Proporcional a uma equipe pequena: um módulo, componentes simples, sem frameworks.
- C++ define regras e contratos. Blueprints derivados configuram valores, malhas, sons e apresentação.
- Uma abstração só entra quando dois casos reais precisam dela.
- Comunicação por eventos (delegates) quando o emissor não deve conhecer quem escuta; chamada direta quando deve.

## Ideia central: duas escolhas independentes

As três opções do primeiro protótipo combinam **2 esquemas de movimento** com **2 modos de câmera**. Separar os dois eixos evita escrever três controladores.

| Opção | Movimento | Câmera |
|---|---|---|
| A | Tanque | Fixa por zonas |
| B | Relativo à câmera | Fixa por zonas |
| C | Relativo à câmera | Terceira pessoa |

## Classes

```mermaid
flowchart LR
  Input[Enhanced Input] --> PC[ATDGPlayerController]
  PC -- intenção e ângulo da visão --> Loco[UTDGLocomotionComponent]
  Loco --> CMC[CharacterMovement]
  Zone[ATDGCameraZone] -- entrou / saiu --> Dir[UTDGCameraDirectorComponent]
  Dir -- OnCameraCut --> PC
  Dir --> VT[View Target]
  Dir --> Follow[ATDGFollowCamera]
  PC -- mirar, atacar, ponto sob a mira --> Combat[UTDGCombatComponent]
  Combat -- parar e virar o corpo --> Loco
  Combat -- dano --> Target[Alvo: ITDGCombatTarget]
  Combat -. OnAttack .-> HUD
  PC -- interagir --> Int[UTDGInteractionComponent]
  Int -- ITDGInteractable --> Obj[Porta ou objeto]
  HUD[ATDGPrototypeHUD] -. lê o alvo .-> Int
```

| Peça | Vive em | Responsabilidade | Não faz |
|---|---|---|---|
| `ATDGPlayerController` | n/a | Traduz input em intenção; repassa o corte ao personagem | Mover o personagem |
| `UTDGLocomotionComponent` | Personagem | Intenção + ângulo da visão → movimento e rotação | Conhecer câmeras concretas |
| `UTDGCameraDirectorComponent` | Controller | Escolhe a câmera ativa; emite `OnCameraCut` | Ler input |
| `ATDGCameraZone` | Mapa | Volume com câmera associada e prioridade | Decidir a troca sozinho |
| `ATDGFollowCamera` | Criada pelo diretor | Terceira pessoa com colisão de câmera | Ficar presa ao personagem |
| `UTDGCombatComponent` | Personagem | Estados da arma, escolha de alvo, golpe e dano; avisa por `OnAttack` | Saber qual câmera está ativa |
| `UTDGWeaponConfig` | Data Asset | Números de um ataque: dano, alcance, raio e tempos | Ter lógica |
| `ITDGCombatTarget` | Alvos | Ainda pode ser alvo? | Receber dano: isso é `TakeDamage`, da Unreal |
| `UTDGInteractionComponent` | Personagem | Seleciona o alvo por distância e direção do personagem | Usar o centro da tela |
| `ITDGInteractable` | Objetos | Pode interagir? Qual texto? Execute | Conhecer o jogador concreto |

O GameMode apenas define classes padrão. Regras de porta, dano ou pista nunca ficam nele.

**Regras sem mundo.** `TDGMovementRules.h`, `TDGZoneSelector.h`, `TDGTargetRules.h`, `TDGAttackState.h` e `TDGAimRules.h` recebem valores e devolvem valores. Os componentes só fazem a ligação com a Unreal. Isso permite testar a regra sem abrir mapa.

**Dependência proibida.** Nada fora de `Prototype/` inclui arquivos de `Prototype/`. Essa pasta será apagada. Do mesmo modo, `Combat/` não inclui nada de `Camera/` nem de `Player/` ([D-009](DECISIONS.md)).

### Por que a câmera fica no controller

A visão pertence ao jogador, não ao corpo. Se o personagem fosse dono da câmera, como no Third Person Template, trocar de perspectiva exigiria alterar o personagem e tudo que depende dele.

### Por que a interação parte do personagem

Com câmera fixa, o centro da tela não indica para onde o personagem olha. Selecionar por distância e direção do corpo funciona igual em A, B e C, e a mesma porta serve às três.

### Como um só combate serve a três câmeras

O combate não pergunta qual é a câmera. O controller, que sabe, escolhe uma de duas formas de mirar: *travar num alvo* (A e B) ou *seguir um ponto* (C). Dali em diante é tudo igual: o corpo para, vira, e o golpe sai dele.

Em C há dois traçados. O primeiro parte da câmera e acha o ponto sob a mira. O segundo parte do corpo e vai até esse ponto. Sem o segundo, o tiro atravessaria a quina que a câmera enxerga por cima do ombro.

A ordem em cada quadro é controller, combate, locomotion e CharacterMovement. Assim o corpo vira para o alvo no mesmo quadro em que ele foi escolhido.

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
| Gameplay Tags | Fase 2 | Estados de puzzle e pistas |
| Subsystem de GameInstance | Fase 4 | Progressão e save precisam sobreviver à troca de mapa |
| Gameplay Ability System | Não | Duas armas e poucos estados cabem em componentes. Reavaliar se surgirem muitos efeitos combinados |
| Plugin Gameplay Cameras | Não | Marcado como experimental na 5.7 |
| Vários módulos C++ | Não | Custo de manutenção sem ganho neste tamanho |

`Tick` só para o que é contínuo, como o movimento. Detecção de interação usa overlap ou timer.

## Organização do código

```
Source/TerraDaGaroa/
├── TerraDaGaroa.Build.cs
├── TerraDaGaroa.h / .cpp      # módulo e LogTDG
├── Player/                    # controller e input
├── Character/                 # personagem e movimento
├── Camera/                    # zonas, diretor e terceira pessoa
├── Combat/                    # arma, estados, mira e contrato de alvo
├── Interaction/               # contrato e seleção do objeto
├── Targeting/                 # pontuação de alvo, usada por interação e combate
├── Prototype/                 # descartável: porta, alvos, HUD, playtest, medição
└── Tests/                     # testes de automação
```

Pastas por feature nascem junto com a primeira classe de cada uma. Os includes partem da raiz do módulo: `#include "Camera/TDGCameraZone.h"`.

## Renderização

Forward Rendering com luz dinâmica e shadow maps comuns, em DirectX 12 com SM6. Lumen, Virtual Shadow Maps, Substrate, antialiasing temporal e Ray Tracing estão desligados. Números, motivos e limites em [D-006](DECISIONS.md) e [D-005](DECISIONS.md).

O protótipo roda com resolução interna de 640x360 ampliada sem filtro. O valor fica em `BP_PrototypeGameMode`, porque a resolução do jogo ainda será decidida na Fase 3.

**Regra para iluminação:** no máximo quatro luzes dinâmicas com sombra alcançando o mesmo ponto. Desligue `Cast Shadows` nas luzes de preenchimento.

**Como repetir a medição:** [TESTING.md](TESTING.md#medição-de-desempenho).

## Riscos técnicos

- **Caminhos longos:** o Windows desta máquina limita caminhos a 260 caracteres. Mantenha nomes de pastas e assets curtos.
- **Binários em equipe:** `.uasset` e `.umap` não aceitam merge. Ver [AGENTS.md](../AGENTS.md#versionamento).
- **Persistência tardia:** o save chega na Fase 4, mas objetos interativos precisam de ID estável desde a Fase 2.

## Para estudar antes da Fase 1

Control Rotation e rotação do ator; View Target e PlayerCameraManager; contextos do Enhanced Input; canais de colisão e overlaps; delegates; tempo de vida de `UObject` e `UPROPERTY`.
