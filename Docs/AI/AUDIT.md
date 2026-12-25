# Auditoria do projeto para a IA

Estado em 24/12/2026, na `main`, commit `e51646f` (tag `v0.3.0`). Leitura apenas: nada foi alterado. Os números de linha valem para esse commit.

> Este é o retrato de antes da criatura. No mesmo dia, a branch `proto/ouvinte` acrescentou som, navegação e a primeira IA, e no dia 25 veio o primeiro personagem animado. O estado atual está em [GAMEPLAY_SYSTEMS](../GAMEPLAY_SYSTEMS.md).

## Em resumo

A base ajuda: sistemas pequenos, separados, com regras testáveis. O que falta é justamente o que a IA mais usa. **O projeto ainda não tem nenhum som, nenhum personagem animado, navegação nem vida do jogador.**

## Classificação

### 1. Implementado e verificado

Editor e Game compilam na `main`, e os 43 testes passam (24/12/2026).

| Sistema | Prova |
|---|---|
| Movimento com andar e correr, controles A e B | [TDGLocomotionComponent.h](../../Source/TerraDaGaroa/Character/TDGLocomotionComponent.h), [TDGLocomotionConfig.h](../../Source/TerraDaGaroa/Character/TDGLocomotionConfig.h#L17), 5 testes |
| Câmera fixa por zonas | [TDGCameraZone.cpp](../../Source/TerraDaGaroa/Camera/TDGCameraZone.cpp), [TDGZoneSelector.h](../../Source/TerraDaGaroa/Camera/TDGZoneSelector.h), 4 testes |
| Interação por interface | [TDGInteractable.h](../../Source/TerraDaGaroa/Interaction/TDGInteractable.h), 3 testes |
| Mira, tiro e faca | [TDGCombatComponent.cpp](../../Source/TerraDaGaroa/Combat/TDGCombatComponent.cpp), 17 testes |
| Visual PSX em três estilos | [Visual/](../../Source/TerraDaGaroa/Visual), 6 testes contando a rua e as regras de arte |
| Registro de partidas em CSV | [TDGPlaytestRecorder.cpp](../../Source/TerraDaGaroa/Prototype/TDGPlaytestRecorder.cpp#L42), 4 testes |
| Medição de GPU no pacote | [TDGPrototypeGameMode.cpp](../../Source/TerraDaGaroa/Prototype/TDGPrototypeGameMode.cpp#L15), resultados em [D-017](../DECISIONS.md#d-017-visual-psx-por-estilos) |

### 2. Implementado, ainda não validado

| Item | O que falta |
|---|---|
| Controles A e B | Playtest com pessoas de fora |
| Mira pelo corpo e facada forte | O mesmo playtest |
| Visual PSX | Aprovação da equipe |

### 3. Parcial

| Item | O que existe | O que falta para a IA |
|---|---|---|
| Porta | Abre por interação | [Fecha sozinha](../../Source/TerraDaGaroa/Prototype/TDGPrototypeDoor.cpp#L53) quando qualquer personagem se afasta. Não tem tranca, encostada nem dono |
| Chuva | Imagem, no material da rua | Nenhum estado que o jogo possa ler |
| Alvo que avança | [TDGPrototypeTarget.cpp](../../Source/TerraDaGaroa/Prototype/TDGPrototypeTarget.cpp) anda em linha reta | Não decide, não desvia e não navega |
| Interruptor | Avisa quando muda, por [OnToggled](../../Source/TerraDaGaroa/Prototype/TDGPrototypeSwitch.h#L25) | Bom modelo para TV e luz |

### 4. Só documentado

Inimigo comum (Fase 6), inventário e save (Fase 4), escritório mental (Fase 7), sanidade (Fase 8), combate completo (Fase 5). Fonte: [ROADMAP](../ROADMAP.md).

### 5. Não existe

| Falta | Como foi conferido |
|---|---|
| IA e navegação | `Build.cs` não inclui `AIModule` nem `NavigationSystem`; `Config/` não tem nada de navegação |
| Som | Nenhum uso de áudio em `Source/` e nenhum asset de som em `Content/TDG` |
| Animação com esqueleto | Só um teste de regras de arte cita malhas com esqueleto |
| Vida, dano e morte do jogador | `Health` só existe no [alvo de teste](../../Source/TerraDaGaroa/Prototype/TDGPrototypeTarget.h#L116) |
| Agachar, passos, tipos de piso, esconderijos | Nenhuma ocorrência no código nem em `Config/` |
| Canais de colisão próprios e Gameplay Tags | `Config/` não define nenhum |
| Clima como sistema | Só o material da chuva |

### 6. Não foi possível verificar

| Item | Motivo |
|---|---|
| Interior dos três mapas | `.umap` é binário. Procurei nomes de atores no arquivo e não achei malha de navegação, mas isso é indício, não prova |
| Blueprints e Data Assets | Binários. Os valores citados são os padrões do C++, e os assets podem ter outros |
| Documentos de design no Google Drive | A pasta pública só tem dois pacotes `.zip`. Se houver outra, não tenho acesso |

## O que dá para reaproveitar

| Peça | Uso na IA |
|---|---|
| `ITDGInteractable` | Portas, TV e janela do protótipo |
| `UTDGLocomotionConfig` | Ganha a velocidade do passo leve |
| `ATDGCameraZone` | Já [ignora quem não tem câmera](../../Source/TerraDaGaroa/Camera/TDGCameraZone.cpp#L96), então a criatura não troca enquadramentos |
| `OnAttack` | [Um evento por ataque](../../Source/TerraDaGaroa/Combat/TDGCombatComponent.h#L98): vira o ruído do tiro no M3 |
| `ITDGCombatTarget` e `TakeDamage` | A criatura atordoa por aqui no M3, sem mudar o combate |
| `TDGPlaytestRecorder` | Modelo para o registro da criatura |
| `-TDGBench` | Medir o custo da IA |
| `Tests/TDGTestWorld.h` | Mundo de teste para som e portas |

## Cuidados encontrados no código

- **O tiro não acerta um personagem comum da Unreal.** Ele usa o canal Visibility ([TDGCombatComponent.cpp](../../Source/TerraDaGaroa/Combat/TDGCombatComponent.cpp#L291)), que os perfis padrão de personagem ignoram. A criatura vai precisar de um volume próprio de acerto, no M3.
- **A trava da tecla `T` só procura objetos dinâmicos do cenário** ([linha 256](../../Source/TerraDaGaroa/Combat/TDGCombatComponent.cpp#L256)). O mesmo volume resolve.
- **Sem arma, o combate não faz nada** ([linha 149](../../Source/TerraDaGaroa/Combat/TDGCombatComponent.cpp#L149)). Isso permite o M1 desarmado sem mexer no combate.
- **`Prototype/` será descartada.** O código definitivo da IA não pode depender dela. Mapa, objetivo e porta de teste do M1 ficam lá.

## Versões e ferramentas

| Item | Situação |
|---|---|
| Unreal Engine | 5.7.4, confirmada na instalação e no projeto |
| Módulo C++ | Um, `TerraDaGaroa` |
| Plugins ligados | Modeling Tools (editor). Visual Studio Tools é opcional |
| Máquina de referência | Ryzen 7 5825U com GPU integrada, 16 GB de RAM |
| Folga de desempenho | GPU em 4,9 a 5,2 ms na rua, com limite de 8 ms. A CPU da IA ainda não foi medida |
| MCP para a Unreal | Não há |
| Trello | Lido, somente leitura |

## Divergências entre o pedido, o quadro e o projeto

| Assunto | Pedido de IA | Projeto | Tratamento |
|---|---|---|---|
| Câmera | Em aberto | Fixa, confirmada em 23/12/2026 (D-010) | Vale o projeto. O cartão "Decisões confirmadas" do Trello ainda diz que está em aberto |
| Inimigo | Prioridade | Fase 6, depois de inventário e combate | Protótipo antecipado, registrado em [D-021](../DECISIONS.md#d-021-protótipo-da-criatura-antes-de-inventário-e-combate) |
| Perseguidor | Em avaliação | "Não implementar" no roadmap; P2 no quadro | Fica fora do TCC |
| Prazo | Não informado | Não constava | Até 3 meses, informado em 24/12/2026. Falta a data exata |
| Chuva | Tema central | Só visual | Vira regra do jogo no M1 |
