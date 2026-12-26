# Terra da Garoa

Survival horror autoral com estética PSX, desenvolvido como TCC de um curso de desenvolvimento de jogos. Nome provisório.

**Fase atual:** pré-produção. Existe um protótipo jogável de câmera, movimentação e mira, à espera de playtest, uma rua de teste com o visual PSX, à espera da aprovação da equipe, e um prédio em caixas cinza com a primeira criatura, que caça pelo som. Um segundo mapa desse prédio tem um telefone para atraí-la. O personagem é um boneco animado provisório. A câmera será fixa. O esquema de controle ainda não foi escolhido.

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

Em um terminal PowerShell, clone o projeto em uma pasta de caminho curto. `git lfs install` só é necessário uma vez por computador.

```powershell
git lfs install
```

```powershell
git clone https://github.com/DiogoJP202/Terra_da_garoa.git
```

Depois, na raiz do projeto:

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
| `.\Scripts\New-Package.ps1 -StartMap L_Prototype_Creature` | O mesmo, abrindo direto no mapa da criatura |
| `.\Scripts\New-Package.ps1 -StartMap L_Prototype_Phone` | O mesmo, abrindo direto no mapa do telefone |
| `.\Scripts\New-Package.ps1 -StartMap L_Prototype_Foundation` | O mesmo, abrindo na demonstração completa |

As builds têm nomes como `TerraDaGaroa-v0.2.0.19-mira`: a última versão, quantos commits vieram depois dela e o assunto, tirado da branch. Use `-Name laser` para escolher o assunto e `-WhatIf` para ver o nome sem gerar nada.

## Jogar o protótipo

Abra o projeto e aperte Play, ou execute um pacote gerado. No mapa que abre com o jogo, o objetivo é derrubar os alvos que encontrar e usar o interruptor da última sala.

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
| `B` | Trocar o corpo do boneco: que dobra ou em partes |
| `M` | Trocar de mapa: protótipo, rua com garoa, prédio da criatura ou prédio com telefone |
| `R` | Voltar ao início e medir de novo |

**No prédio da criatura,** pegue o documento no escritório e volte para a rua. Ela é cega e ouve tudo o que você ouve: jogue com fone. Não há arma, e as teclas `1`, `2` e `T` não valem. A tela mostra só as quatro primeiras teclas; as outras são de quem testa. `V`, `B` e `M` valem aqui também.

| Tecla | Ação |
|---|---|
| `WASD` | Andar pela tela |
| `Shift` | Correr. Faz muito barulho, e ela é mais rápida |
| `Ctrl` esquerdo, segurado | Passo leve |
| `E` | Portas, janela, TV e documento |
| `R` | Recomeçar |
| `C` | Trocar entre seco e chuva forte, e recomeçar |
| `P` | Painel que explica o que ela ouviu |

**No prédio com telefone,** um bilhete no balcão da recepção traz dois ramais. Ligue do orelhão da rua, e ela corre para o aparelho que tocar.

| Tecla no orelhão | Ação |
|---|---|
| `0` a `9`, em cima ou no teclado numérico | Discar |
| `E` ou `WASD` | Largar o fone. Uma ligação em andamento continua |

**Na demonstração da fundação,** `L_Prototype_Foundation`, busque a pasta do apartamento 32 no arquivo trancado e volte para a rua. O jogo abre em uma tela de início e grava o progresso no relógio de ponto da copa. Ser pego fere, mas não termina a partida. Para chegar a ela, use o pacote com `-StartMap` ou abra o mapa no editor: a tecla `M` não passa por ela.

| Tecla | Ação |
|---|---|
| `WASD`, `Shift`, `Ctrl` | Andar, correr, andar quase sem som |
| `E` | Pegar, ler, abrir, usar |
| `Tab` ou `I` | Pertences e documentos |
| `P` ou `Esc` | Pausa, com o objetivo e os controles |

## Estrutura

```
Config/                 Configurações da Unreal
Content/TDG/            Conteúdo do jogo
Source/TerraDaGaroa/    Código C++ e testes
Art/                    Fontes da arte e dos sons provisórios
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
| [P0_STATUS](Docs/P0_STATUS.md) | Estado da fundação: o que foi testado e o que falta |

## Como contribuir

1. Crie uma branch curta a partir da `main`: `feat/`, `proto/`, `art/`, `fix/` ou `docs/`.
2. Avise a equipe antes de editar um mapa ou Blueprint. Arquivos `.umap` e `.uasset` não aceitam merge.
3. Compile e rode os testes.
4. Faça commits pequenos no formato `tipo: descrição`, por exemplo `feat: adiciona zona de câmera`.
5. Atualize a documentação afetada no mesmo commit.

Regras completas em [AGENTS.md](AGENTS.md).
