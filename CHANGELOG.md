# Changelog

Formato inspirado em [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/). Versões seguem `vX.Y.Z`; antes da `v1.0.0`, cada versão menor marca o fim de uma fase.

## Não lançado

Fundação do gameplay: inventário, documentos, inspeção, vida, save, puzzles e trancas, com um mapa jogável do começo ao fim. Ninguém a jogou ainda. Antes dela, o primeiro personagem animado do projeto, provisório, aceito pelo desenvolvedor.

### Adicionado

- Mapa `L_Prototype_Foundation`: rua com chuva, recepção, escritório, corredor, copa, depósito e um arquivo trancado, com tela de início, objetivo e final. Arte provisória feita por script em `Art/Foundation/`.
- Inventário de 8 espaços: pegar, juntar, mover, organizar, combinar, equipar, usar e descartar.
- Documentos e anotações, que não ocupam espaço e podem ser relidos.
- Inspeção de objetos em 3D, com pistas que só aparecem ao virar e aproximar.
- Vida em cinco condições, com monitor cardíaco, gaze que cura e captura que fere e solta.
- Save no relógio de ponto, em dois arquivos com conferência. Continuar, começar de novo e voltar ao último registro.
- Puzzles reutilizáveis, cadeado de números e gavetas.
- Portas com chave, com trinco de um lado, bloqueadas ou quebradas. A porta trancada também segura a criatura.
- Telas de início, pausa, pertences, documentos, inspeção, cadeado e fim, feitas em UMG, com as letras VT323 e Special Elite.
- `Tab` ou `I` abre o inventário também nos mapas da criatura e do telefone.
- Material `M_PSXWorld`, para vestir caixas sem esticar a textura.
- Um robô joga a demonstração inteira pelo teclado, sem ser pego e sendo pego.
- Testes que acusam duas fichas com o mesmo nome ou `Id`, e mapas com mais itens essenciais do que espaços no inventário.
- Medição do custo das telas, em `TDGLong.Foundation.ScreenCost`.
- Boneco animado no lugar da cápsula do jogador, nos quatro mapas: respira, anda, corre, troca os pés ao girar, agacha no passo leve e mira com as duas mãos. Fontes em `Art/Dummy/`.
- Tecla `B`, que troca entre o corpo que dobra e o corpo em partes rígidas.
- Regras de arte para personagens, e testes que reprovam escala, frente, faces, material e caminhada errados.

### Alterado

- Porta, janela e objeto interativo saíram de `Prototype/`. Os mapas antigos continuam iguais.
- Usar um objeto devolve um resultado, com a frase que o jogador lê. A interação ganhou um canal de colisão próprio e não perde mais o foco entre dois objetos vizinhos.
- No orelhão, a tela mostra o número já discado e como largar o fone.
- O passo avança com a distância andada, e o ruído sai quando o pé encosta no chão. De costas, os passos ficam mais curtos.
- A medição de desempenho mostra o personagem.

## v0.4.0 (25/12/2026)

Protótipo da criatura (Fase 2c), no seco e na chuva, que aguarda o teste com cinco pessoas de fora, e telefone para atraí-la (Fase 2d), que fica no jogo.

### Adicionado

- Mapa `L_Prototype_Creature`: pegue um documento e volte à rua sem ser pego. Rua, quatro ambientes, quatro portas, uma janela e uma TV. A porta da rua se fecha sozinha.
- Criatura cega que caça pelo som, com ronda, escuta, investigação, caça e ataque. Ela abre portas, lembra do que ouviu e se acostuma com a TV e as portas.
- Som que anda por salas e portas, com alcance em metros. A criatura e o jogador ouvem pela mesma conta.
- Chuva forte, na tecla `C`: encobre os passos do jogador e os da criatura, mais com a janela aberta. Um relâmpago avisa 2 s antes de cada trovão, que encobre até uma porta batida.
- Passo leve, no `Ctrl` esquerdo. O jeito de andar também define o barulho das portas.
- Doze sons provisórios, feitos por script em `Art/Creature/`.
- Painel, na tecla `P`, que mostra a conta por trás de cada decisão dela.
- Partidas que se repetem com a mesma semente (`TDG.Seed` no console).
- Registro de cada partida em `criatura_v1.csv` e `criatura_v1_eventos.csv`, para conferir o que a pessoa contou.
- A medição de desempenho inclui a criatura caçando.
- `New-Package.ps1 -StartMap`, para a build abrir em um mapa escolhido.
- Mapa `L_Prototype_Phone`: o mesmo prédio, com um orelhão na rua, dois telefones e um bilhete com os ramais. Ligar para o ramal certo tira a criatura do caminho.
- Telefone de disco com câmera de perto: o jogador digita o número, e a mão do personagem disca.
- Linha aberta: quando a criatura derruba o fone, a rua e aquele cômodo passam a se ouvir.
- Oito sons provisórios do telefone, feitos por script em `Art/Phone/`.
- As ligações entram no registro de acontecimentos.
- Teste que impede a criatura de conhecer o jogador e o som de conhecer o resto do jogo.

### Alterado

- A navegação da Unreal foi ajustada para portas de 0,90 m.
- O console também abre em teclado brasileiro, na tecla à esquerda do `1`.

## v0.3.0 (24/12/2026)

Teste de mira da Fase 2b, que aguarda playtest, e visual PSX da Fase 3, que aguarda aprovação da equipe. A câmera fixa foi confirmada; a escolha entre os controles A e B continua em aberto.

### Adicionado

- Estilo visual com três opções, na tecla `V`: PS1, Suave (sem tremor e distorção) e Limpo.
- Material-base `M_PSX`, com vértices que tremem, texturas que entortam e transparência por pontos.
- Rua com garoa, na tecla `M`, com três câmeras e três alvos. Os objetos são provisórios.
- Teste que confere sozinho as regras de arte.
- Mira pelo corpo, com as mesmas regras nos dois esquemas de controle: as teclas viram o personagem e o mouse ajusta a mira. Um laser vermelho mostra onde o tiro vai bater.
- Trava automática na tecla `T`, para comparar com a mira pelo corpo.
- Disparo, facada rápida (um toque) e facada forte (segurar e soltar), que empurra o alvo que avança.
- Cabeça nos alvos, com o dobro do dano.
- Quatro alvos parados e um que avança, no mapa `L_Prototype_Camera`. `R` recoloca todos.
- Marcador do alvo travado na tela, com seta na borda quando ele está fora do quadro.
- Dados de mira no registro de playtest, agora em `playtest_mira_v2.csv`.

### Alterado

- A resolução interna sai do GameMode e passa a acompanhar o tamanho da tela, sempre com pixels de tamanho inteiro.
- A medição de desempenho compara 360 e 270 linhas. A de 1080p saiu, porque já se sabe que não cabe.
- O tempo do percurso conta a partir da primeira ação, e não só do primeiro passo.
- A pontuação de alvo saiu de `Interaction/` para `Targeting/`, porque o combate também a usa.
- Builds com nome legível, como `TerraDaGaroa-v0.2.0.19-mira`, em vez de data e commit.

### Removido

- Câmera de terceira pessoa (opção C), com a confirmação da câmera fixa.

## v0.2.0 (23/12/2026)

Protótipo de câmera e movimentação. A Fase 1 está implementada e aguarda playtest: a perspectiva do jogo continua em aberto e o renderer é provisório.

### Adicionado

- Mapa `L_Prototype_Camera` em geometria simples, com sete zonas de câmera, duas portas e um interruptor.
- Movimento de tanque e relativo à câmera, com trava de direção nos cortes.
- Câmera por zonas e câmera de terceira pessoa, alternáveis sem reiniciar.
- Interação por proximidade e direção do personagem, independente da câmera.
- Registro automático de playtest em CSV, sem dados pessoais.
- Modo de medição de desempenho (`-TDGBench`).
- Script `New-Package.ps1` e guia de leitura do código.

### Alterado

- Mapa padrão: de `L_Dev_Startup` para `L_Prototype_Camera`.
- Jogo passa a usar a resolução nativa em Windows com escala de tela.
- Renderer: Forward, sem Lumen, sem sombras virtuais, sem Substrate e sem antialiasing temporal, por medição ([D-006](Docs/DECISIONS.md)).
- Testes rodam com passo de tempo fixo.

## v0.1.0 (23/12/2026)

Base técnica, sem gameplay. Fim da Fase 0.

### Adicionado

- Repositório Git local com Git LFS para binários.
- Categoria de log `LogTDG` e testes de fumaça do módulo e do mapa padrão.
- Mapa inicial `L_Dev_Startup`.
- Scripts de diagnóstico, geração de solution, compilação, testes e abertura do editor.
- Documentação inicial.

### Alterado

- Mapa padrão: do OpenWorld da engine para `L_Dev_Startup`.
- Ray Tracing desligado.
- Plugin VisualStudioTools marcado como opcional.

### Removido

- Plugin AndroidFileServer desligado, e a seção com token gerado saiu de `DefaultEngine.ini`.
