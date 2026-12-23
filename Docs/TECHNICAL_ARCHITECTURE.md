# Arquitetura técnica

## Estado atual

**Implementado:** módulo C++ `TerraDaGaroa` com a categoria de log `LogTDG`, dois testes de fumaça e o mapa `L_Dev_Startup`. Não existe nenhuma classe de gameplay.

**Todo o restante deste documento é proposta para a Fase 1**, ainda não implementada.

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

## Classes propostas

```mermaid
flowchart LR
  Input[Enhanced Input] --> PC[ATDGPlayerController]
  PC -- intenção --> Loco[UTDGLocomotionComponent]
  Loco --> CMC[CharacterMovement]
  Zone[ATDGCameraZone] -- entrou / saiu --> Dir[UTDGCameraDirectorComponent]
  Dir -- base de direção e OnCameraCut --> Loco
  Dir --> VT[View Target]
  PC -- interagir --> Int[UTDGInteractionComponent]
  Int -- ITDGInteractable --> Obj[Porta ou objeto]
  Int -- OnFocusChanged --> UI[Widget]
```

| Peça | Vive em | Responsabilidade | Não faz |
|---|---|---|---|
| `ATDGPlayerController` | n/a | Traduz input em intenção; alterna A, B e C no teste | Mover o personagem |
| `UTDGLocomotionComponent` | Personagem | Intenção + base de direção → movimento e rotação | Conhecer câmeras concretas |
| `UTDGCameraDirectorComponent` | Controller | Escolhe a câmera ativa; emite `OnCameraCut` | Ler input |
| `ATDGCameraZone` | Mapa | Volume com câmera associada e prioridade | Decidir a troca sozinho |
| `UTDGInteractionComponent` | Personagem | Seleciona o alvo por distância e direção do personagem | Usar o centro da tela |
| `ITDGInteractable` | Objetos | Pode interagir? Qual texto? Execute | Conhecer o jogador concreto |

O GameMode apenas define classes padrão. Regras de porta, dano ou pista nunca ficam nele.

### Por que a câmera fica no controller

A visão pertence ao jogador, não ao corpo. Se o personagem fosse dono da câmera, como no Third Person Template, trocar de perspectiva exigiria alterar o personagem e tudo que depende dele.

### Por que a interação parte do personagem

Com câmera fixa, o centro da tela não indica para onde o personagem olha. Selecionar por distância e direção do corpo funciona igual em A, B e C, e a mesma porta serve às três.

## Fluxo de uma troca de câmera

1. O personagem entra em uma `ATDGCameraZone`, que avisa o diretor.
2. O diretor compara prioridades. A zona atual continua ativa enquanto o jogador estiver nela, salvo entrada em zona de prioridade maior.
3. Se houver troca, muda o View Target e emite `OnCameraCut`.
4. O locomotion mantém a direção antiga enquanto o direcional seguir pressionado, e adota a nova quando ele for solto ou mudar bastante de direção.

A regra 2 evita que a imagem pisque na fronteira. A regra 4 evita que o personagem dê meia-volta sozinho após um corte.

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
└── Tests/                     # testes de automação
```

Pastas por feature (`Camera/`, `Interaction/`, `Character/`) nascem junto com a primeira classe de cada uma. Os includes partem da raiz do módulo: `#include "Camera/TDGCameraZone.h"`.

## Renderização

O projeto ainda usa os padrões da Unreal 5.7: Deferred, Lumen, Virtual Shadow Maps, Substrate e DirectX 12 com SM6. A única mudança feita foi desligar Ray Tracing ([D-005](DECISIONS.md)).

A escolha do renderer acontece na Fase 1, com medição e antes de existir arte, porque mudar depois custa recompilar shaders e refazer iluminação.

**Método:** computador de referência na tomada, build fora do editor, 1080p, três câmeras fixas de `L_Prototype_Camera`, CSV Profiler e `ProfileGPU`. Registrar CPU, GPU, memória e draw calls de cada configuração.

| Configuração | O que muda |
|---|---|
| 1 | Padrão atual |
| 2 | Sem Lumen, com shadow maps comuns |
| 3 | Igual à 2, com luz estática ou estacionária |
| 4 | Igual à 3, com Forward Rendering |

Hipóteses a testar, ainda sem medição: Lumen e Virtual Shadow Maps são caros demais para GPU integrada; Nanite não traz ganho em malhas low poly; antialiasing temporal borra a pixelização; luz estática combina com câmera fixa, mas exige `r.AllowStaticLighting=True` e lightmaps.

## Riscos técnicos

- **Caminhos longos:** o Windows desta máquina limita caminhos a 260 caracteres. Mantenha nomes de pastas e assets curtos.
- **Binários em equipe:** `.uasset` e `.umap` não aceitam merge. Ver [AGENTS.md](../AGENTS.md#versionamento).
- **Persistência tardia:** o save chega na Fase 4, mas objetos interativos precisam de ID estável desde a Fase 2.

## Para estudar antes da Fase 1

Control Rotation e rotação do ator; View Target e PlayerCameraManager; contextos do Enhanced Input; canais de colisão e overlaps; delegates; tempo de vida de `UObject` e `UPROPERTY`.
