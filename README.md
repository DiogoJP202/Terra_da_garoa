# Terra da Garoa

Survival horror autoral com estética PSX, desenvolvido como TCC de um curso de desenvolvimento de jogos. Nome provisório.

**Fase atual:** pré-produção. Existe um protótipo jogável de câmera, movimentação e mira, à espera de playtest, e uma rua de teste com o visual PSX, à espera da aprovação da equipe. A câmera será fixa. O esquema de controle ainda não foi escolhido.

## Objetivos

- Criar uma experiência de terror com identidade própria: exploração, investigação, puzzles e combate sob tensão.
- Preservar a linguagem visual dos jogos de PS1 com usabilidade moderna.
- Manter uma base de código que a equipe consiga entender, modificar e explicar.

## Tecnologias

- Unreal Engine **5.7.4**, com C++ e Blueprints
- Enhanced Input
- Git com Git LFS
- Scripts em PowerShell
- Plataforma inicial: Windows

## Requisitos

| Ferramenta | Versão |
|---|---|
| Unreal Engine | 5.7.4, pelo Epic Games Launcher |
| Visual Studio | 2022 (17.14), com os componentes do arquivo `.vsconfig` |
| Git e Git LFS | Versões atuais |
| Espaço em disco | 20 GB livres, além da engine |

Para instalar os componentes do Visual Studio: Visual Studio Installer > **Mais** > **Importar configuração** > selecione `.vsconfig`.

## Primeira configuração

Execute na raiz do projeto, em um terminal PowerShell. Depois de clonar, `git lfs install` só é necessário uma vez por computador.

```powershell
.\Scripts\Test-Environment.ps1
```

```powershell
.\Scripts\Update-ProjectFiles.ps1
```

```powershell
.\Scripts\Build-Project.ps1
```

```powershell
.\Scripts\Open-Editor.ps1
```

Se a Unreal estiver em um local não detectado, defina a variável de ambiente `TDG_UE_ROOT` com a pasta que contém `Engine`.

## Comandos

| Comando | O que faz |
|---|---|
| `.\Scripts\Test-Environment.ps1` | Verifica o ambiente, sem alterar nada |
| `.\Scripts\Update-ProjectFiles.ps1` | Gera a solution do Visual Studio |
| `.\Scripts\Build-Project.ps1` | Compila o target Editor |
| `.\Scripts\Build-Project.ps1 -Target Game` | Compila o executável do jogo |
| `.\Scripts\Open-Editor.ps1` | Abre o projeto |
| `.\Scripts\Invoke-Tests.ps1` | Executa os testes automatizados |
| `.\Scripts\New-Package.ps1` | Gera em `Builds/` uma versão que roda fora do editor |

As builds têm nomes como `TerraDaGaroa-v0.2.0.19-mira`: a última versão, quantos commits vieram depois dela e o assunto, tirado da branch. Use `-Name laser` para escolher o assunto e `-WhatIf` para ver o nome sem gerar nada.

## Jogar o protótipo

Abra o projeto e aperte Play, ou execute um pacote gerado. O objetivo é derrubar os alvos que encontrar e usar o interruptor da última sala.

| Tecla | Ação |
|---|---|
| `WASD` | Andar |
| `Shift` | Correr |
| `E` | Interagir |
| Botão direito, segurado | Mirar. O personagem para de andar, as teclas viram o corpo e o mouse ajusta a mira |
| Botão esquerdo, mirando | Disparar |
| Botão esquerdo, sem mirar | Faca: um toque é rápido, segurar e soltar é forte |
| `T` | Alternar entre a mira pelo corpo e a trava automática |
| `1` `2` | Trocar entre os controles A (tanque) e B (movimento pela tela) |
| `V` | Trocar o visual: PS1, Suave ou Limpo |
| `M` | Trocar entre o mapa do protótipo e a rua com garoa |
| `R` | Voltar ao início e medir de novo |

## Estrutura

```
Config/                 Configurações da Unreal
Content/TDG/            Conteúdo do jogo
Source/TerraDaGaroa/    Código C++ e testes
Art/                    Fontes da arte: .blend e .png
Scripts/                Automação em PowerShell
Docs/                   Documentação
```

Pastas de conteúdo nascem junto com o primeiro asset real. Experimentos ficam em `Content/TDG/Prototypes/` e nunca são referenciados por conteúdo definitivo.

## Documentação

| Documento | Conteúdo |
|---|---|
| [GAME_DESIGN](Docs/GAME_DESIGN.md) | Visão, hipóteses e questões em aberto |
| [TECHNICAL_ARCHITECTURE](Docs/TECHNICAL_ARCHITECTURE.md) | Organização técnica e responsabilidades |
| [CODE_GUIDE](Docs/CODE_GUIDE.md) | Por onde começar a ler o código |
| [GAMEPLAY_SYSTEMS](Docs/GAMEPLAY_SYSTEMS.md) | Estado e regras de cada sistema |
| [ART_PIPELINE](Docs/ART_PIPELINE.md) | Nomes, escala, exportação e importação |
| [TESTING](Docs/TESTING.md) | Testes e playtests |
| [DECISIONS](Docs/DECISIONS.md) | Decisões e justificativas |
| [ROADMAP](Docs/ROADMAP.md) | Fases e dependências |

## Como contribuir

1. Crie uma branch curta a partir da `main`: `feat/`, `proto/`, `art/`, `fix/` ou `docs/`.
2. Avise a equipe antes de editar um mapa ou Blueprint. Arquivos `.umap` e `.uasset` não aceitam merge.
3. Compile e rode os testes.
4. Faça commits pequenos no formato `tipo: descrição`, por exemplo `feat: adiciona zona de câmera`.
5. Atualize a documentação afetada no mesmo commit.

Regras completas em [AGENTS.md](AGENTS.md).
