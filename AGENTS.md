# Instruções para agentes de desenvolvimento

Fonte única das regras do projeto, para pessoas e agentes. O [CLAUDE.md](CLAUDE.md) importa este arquivo.

## Contexto

Terra da Garoa é um survival horror autoral com estética PSX, feito como TCC por uma equipe pequena. Está em pré-produção. Existem:

- **A fundação do gameplay** (fases 2 e 4): inventário, documentos, inspeção, vida, save, puzzles e trancas, com um mapa jogável do começo ao fim e conteúdo de teste. Ninguém a jogou ainda. O estado está em [P0_STATUS](Docs/P0_STATUS.md).
- **Protótipos:** câmera, movimento e mira (fases 1 e 2b) e a criatura que caça pelo som (Fase 2c), à espera de playtest; o telefone de disco que a atrai (Fase 2d), que fica no jogo; o visual PSX da Fase 3, à espera de aprovação da equipe; e um boneco animado provisório no lugar da cápsula do jogador, aceito pelo desenvolvedor.

Consulte o estado em [GAMEPLAY_SYSTEMS](Docs/GAMEPLAY_SYSTEMS.md) e a fase atual em [ROADMAP](Docs/ROADMAP.md).

O desenvolvedor responsável precisa conseguir manter e explicar todo o código sem depender de IA. Explique decisões e trade-offs, avance em etapas pequenas e não gere grandes volumes de código sem dizer para que servem.

## Decisões confirmadas

- Unreal Engine 5.7.4, um módulo C++, projeto Blank.
- C++ para regras e contratos; Blueprints derivados para configuração e apresentação.
- Câmera fixa, por zonas. A terceira pessoa foi descartada (D-010).
- Um único sistema de combate para qualquer câmera.
- Referência de desempenho: GPU integrada.

Esquema de controle (tanque ou relativo à câmera), mecânica central, sanidade, escritório mental e finais **estão em aberto**. Não os trate como requisitos. Detalhes em [DECISIONS](Docs/DECISIONS.md).

## Comandos validados

Execute na raiz do projeto. Os scripts localizam a engine pelo parâmetro `-EngineRoot`, pela variável `TDG_UE_ROOT` ou pelo registro do Windows.

| Comando | Uso |
|---|---|
| `.\Scripts\Test-Environment.ps1` | Diagnóstico somente leitura |
| `.\Scripts\Update-ProjectFiles.ps1` | Solution; após clonar ou criar, mover ou remover arquivos C++ |
| `.\Scripts\Build-Project.ps1` | Target Editor. Exige o editor fechado |
| `.\Scripts\Build-Project.ps1 -Target Game` | Executável do jogo |
| `.\Scripts\Invoke-Tests.ps1` | Testes automatizados |
| `.\Scripts\New-Package.ps1` | Versão que roda fora do editor, em `Builds/` |
| `.\Scripts\New-Package.ps1 -StartMap L_Prototype_Creature` | O mesmo, abrindo direto em outro mapa |
| `.\Scripts\Open-Editor.ps1` | Abre o projeto |

Só acrescente comandos a esta tabela depois de executá-los com sucesso.

## Regras de implementação

- Separe input, movimento, câmera, interação, combate e interface. Uma porta não sabe qual câmera está ativa.
- Não concentre lógica no personagem nem no GameMode.
- Prefira eventos a `Tick`. Não faça buscas globais recorrentes por atores.
- Evite referências rígidas a assets em C++. Exponha a propriedade e configure no Blueprint ou em Data Asset.
- Valores ajustáveis ficam em propriedades ou Data Assets, não no meio do código.
- Não crie abstração sem dois casos reais de uso.
- Não adicione plugin, módulo ou framework sem registrar o motivo em [DECISIONS](Docs/DECISIONS.md).
- Não crie pastas vazias nem código para fases futuras.
- `Sound/` não inclui nenhuma outra pasta do jogo, e `Enemy/` e `Weather/` só incluem `Sound/`: a criatura não pode saber onde o jogador está nem se chove. Um teste confere.
- Regra não conhece tela: `Inventory/`, `Documents/`, `Health/`, `Persistence/` e `Puzzles/` não incluem `UI/`. Só `Encounter/` conhece a criatura e a vida ao mesmo tempo. O mesmo teste confere.
- Objeto do mapa que precisa ser lembrado pelo save leva um `UTDGPersistentComponent`. O estado chega depois do `BeginPlay`: não decida nada nele como se já soubesse o que aconteceu.
- `Id` de item, documento, puzzle e ponto de registro não muda depois que alguém salvou.
- Nada fora de `Source/TerraDaGaroa/Prototype/` inclui arquivos dessa pasta. Ela será descartada. Só os testes podem usá-la.

## Convenções

- Identificadores em inglês. Comentários, documentação e commits em português.
- Classes C++ com `TDG` após o prefixo da Unreal: `ATDGCameraZone`, `UTDGInteractionComponent`, `ITDGInteractable`.
- Pastas por feature dentro do módulo. Includes partem da raiz dele: `#include "Camera/TDGCameraZone.h"`.
- Log com `UE_LOG(LogTDG, ...)`.
- Comentários explicam o motivo, não repetem o código.
- Nomes de assets em [ART_PIPELINE](Docs/ART_PIPELINE.md).
- Scripts `.ps1` e `.psm1` em **UTF-8 com BOM**, compatíveis com Windows PowerShell 5.1 e sem caminhos fixos.

## Testes e conclusão

Antes de dizer que algo funciona, compile os dois targets e rode os testes. Relate o que foi de fato executado e diferencie: implementado e validado, implementado e não validado, planejado, bloqueado, aguardando decisão. Procedimentos em [TESTING](Docs/TESTING.md).

## Versionamento

- `main` sempre compila e abre. Trabalhe em branches curtas: `feat/`, `proto/`, `art/`, `fix/`, `docs/`.
- Commits pequenos, no formato `tipo: descrição`. Tipos: `feat`, `fix`, `proto`, `art`, `docs`, `chore`, `test`, `refactor`.
- Checkpoints estáveis recebem tag `vX.Y.Z` e entrada no [CHANGELOG](CHANGELOG.md).
- Sem autorização explícita, não faça push, force push, reset destrutivo, exclusão de branches nem publicação do repositório.
- Verifique `git status` antes de mudar algo e preserve alterações que não são suas.

### Arquivos binários

- `.uasset` e `.umap` ficam no Git LFS e **não aceitam merge**. Em conflito, uma das versões é perdida.
- Cada mapa e Blueprint tem um dono por vez. Combine com a equipe antes de editar.
- Mova e renomeie assets pelo Content Browser, nunca pelo Explorer, para preservar referências.
- Quando o remoto existir: acrescente `lockable` a `*.uasset` e `*.umap` no `.gitattributes` e use `git lfs lock <arquivo>`. Antes disso, o atributo deixaria os arquivos presos em somente leitura.

### Recuperação

- Ver uma versão antiga de um arquivo: `git restore --source=<commit> -- <arquivo>`, com o editor fechado.
- Desfazer um commit já compartilhado: `git revert <commit>`.
- Backup: o remoto é o `origin`, em <https://github.com/DiogoJP202/Terra_da_garoa> ([D-026](Docs/DECISIONS.md#d-026-repositório-público-no-github)). Ele só tem o que foi enviado: `git status -sb` mostra se falta algo.

## Restrições técnicas

- Windows com limite de 260 caracteres por caminho: mantenha nomes curtos.
- Não altere configurações de renderização sem medir. Mudanças em `r.Substrate`, `r.AllowStaticLighting` e `r.ForwardShading` recompilam shaders.
- **O repositório é público.** Nunca versione tokens, credenciais ou contatos de pessoas. O template da Unreal gera um token em `DefaultEngine.ini` quando o plugin AndroidFileServer está ativo; ele está desligado neste projeto.

## Erros conhecidos

| Sintoma | Causa | Solução |
|---|---|---|
| Compilação recusada com o editor aberto | O editor mantém as DLLs em uso | Feche o editor, ou use Live Coding (Ctrl+Alt+F11) para mudanças em `.cpp` |
| Script encontra a pasta da Unreal, mas a recusa | Sobras de instalação antiga em `Program Files` | Defina `TDG_UE_ROOT` com a instalação correta |
| Acentos quebrados ou erro de sintaxe em script | Arquivo salvo sem BOM | Salve como UTF-8 com BOM |
| Mapa ou asset com cerca de 130 bytes que não abre | Git LFS inativo ao clonar | `git lfs install` e depois `git lfs pull` |
| Dezenas de arquivos em `Content/__ExternalActors__/Untitled/` | Mapa temporário baseado no template OpenWorld foi salvo ao fechar o editor | Escolha não salvar mapas `Untitled`. Se já foi salvo, apague-o pelo Content Browser |
| `EXCEPTION_INT_DIVIDE_BY_ZERO` ao criar atores com malha por Unreal Python | Defeito da engine com `-nullrhi` | Rode o script de assets com a GPU ativa |
| Tecla simulada em teste não aciona a ação | O Enhanced Input da 5.7 ignora tecla apertada e solta no mesmo quadro | Solte a tecla alguns quadros depois, como em `TDGPrototypeMapTest.cpp` |
| Criatura não passa por uma porta de 0,90 m | A navegação padrão da Unreal exige mais folga | Já ajustado em `Config/DefaultEngine.ini` ([D-022](Docs/DECISIONS.md#d-022-navegação-e-portas-da-criatura)). Não volte ao padrão |
| O console não abre em teclado brasileiro | Nenhuma tecla do ABNT2 é a que a Unreal espera | Use a tecla à esquerda do `1`. Ela foi acrescentada em `Config/DefaultInput.ini` |
| Gatilho dispara antes de o jogador chegar, até através da parede | A esfera de interação do personagem tem 1,80 m de raio e também encosta em caixas de gatilho | Conte só o corpo: compare o componente que encostou com `GetRootComponent()`, como em `ATDGCameraZone` e `ATDGPrototypeMatch` |
| Osso parado em teste, embora a animação funcione no jogo | Sem imagem, a engine não atualiza os ossos de uma malha que ninguém vê | Ponha `VisibilityBasedAnimTickOption` em `AlwaysTickPoseAndRefreshBones` no teste, como em `TDGDummyTest.cpp` |
| Porta destrancada que a criatura continua sem atravessar | A navegação do mapa não aceita mudanças com o jogo rodando | No `RecastNavMesh` do mapa, `Runtime Generation` em `Dynamic Modifiers Only`, e reconstrua a navegação |
| Tela que recusa compilar no editor, com "required widget binding" | Um elemento da tela mudou de nome ou foi apagado | Devolva o nome que a classe em `UI/` procura (`BindWidget`) |
| O pacote para com `Found duplicate PrimaryAssetID` ou `does not match object's real id` | Duas fichas com o mesmo nome de arquivo, ou uma ficha salva antes de a identificação mudar | Renomeie uma pelo Content Browser, ou abra e salve de novo. `TerraDaGaroa.Art.AssetsFollowRules` diz qual é |
| Medição de desempenho com números que triplicam | O computador está na bateria | Ligue na tomada e meça de novo |
| Jogo mudo | A Unreal zera o volume quando a janela perde o foco | Clique na janela do jogo |
| Erro de redefinição que só aparece depois do commit ou em um clone | A Unreal junta vários `.cpp` em um só, menos os que têm mudança sem commit. Dois nomes iguais em namespaces anônimos só se encontram depois | Use nomes diferentes e compile de novo depois do commit |
| Mudança feita à mão em `Saved/Config/Windows/Engine.ini` do pacote some | A engine apaga o arquivo ao fechar | Use `Config/UserEngine.ini` dentro da pasta do jogo, como faz o `New-Package.ps1 -StartMap` |
| `Failed to create pipeline state` no log, só no pacote e só na abertura | A engine pré-compila shaders globais que a GPU integrada recusa | Nenhuma ação: some com `r.PSOPrecache.GlobalShaders=0`, e o jogo não usa esses shaders |
