# Testes

## Testes automatizados

```powershell
.\Scripts\Invoke-Tests.ps1
```

O script abre o editor sem interface, executa os testes cujo nome começa com `TerraDaGaroa` e grava relatório e log em `Saved/Automation/`. Ele falha também quando nenhum teste corresponde ao filtro, para que um nome errado não pareça sucesso.

O tempo do jogo avança em passos fixos de 1/60 s. O resultado não depende da velocidade do computador, e os testes que andam pelo mapa terminam mais rápido que o tempo real.

| Teste | Protege contra |
|---|---|
| `TerraDaGaroa.Smoke.ModuleLoaded` | Módulo C++ que compila, mas não carrega |
| `TerraDaGaroa.Smoke.DefaultMapExists` | Mapa inicial renomeado ou movido, erro que só apareceria no jogo empacotado |
| `TerraDaGaroa.Locomotion.*` | Direção errada, trava do corte que não solta, tanque influenciado pela câmera |
| `TerraDaGaroa.Camera.*` | Câmera piscando na fronteira, personagem invertendo no corte, troca de modo que perde a câmera |
| `TerraDaGaroa.Interaction.*` | Seleção de alvo errada, interação através da parede, porta que só funciona em uma opção |
| `TerraDaGaroa.Combat.*` | Golpe que atravessa parede ou passa do alcance, disparo antes da hora, facada forte sem carga ou sem empurrão, alvo que avança sem parar ou não volta ao lugar |
| `TerraDaGaroa.Aim.*` | Cursor que passa do limite ou vai para o lado errado, tiro que segue o chão, cabeça que não vale mais, trava no alvo errado, troca para o lado errado, personagem que anda mirando, dano diferente entre opções |
| `TerraDaGaroa.Playtest.*` | Dados de playtest incompletos ou contados em dobro |
| `TerraDaGaroa.Visual.*` | Pixels de tamanhos diferentes, estilo que não chega à imagem ou aos materiais |
| `TerraDaGaroa.Art.*` | Asset fora das regras de [ART_PIPELINE](ART_PIPELINE.md), zona sem câmera, mapa sem estilo e luz que perderia a sombra por excesso de vizinhas |
| `TerraDaGaroa.Sound.*` | Som que atravessa parede ou ignora porta, TV que não encobre, passo com alcance errado, jogador ouvindo por uma conta diferente da criatura |
| `TerraDaGaroa.Enemy.*` | Estado errado para cada ruído, memória que não enfraquece, ataque sem aviso ou através da parede, primeiro encontrão sem folga |
| `TerraDaGaroa.Creature.*` | Criatura que sabe onde o jogador está, trava em porta, sai do prédio, pega quem já está na rua, procura para sempre ou muda de ideia a cada ruído |
| `TerraDaGaroa.Creature.Match.*` | Partida que não dá para ganhar ou perder, que não recomeça, que acaba sem o documento ou que não se repete com a mesma semente |
| `TerraDaGaroa.Architecture.FoldersStayApart` | Pasta que inclui o que não deve: o som conhecendo o jogo, a criatura conhecendo o jogador, código definitivo usando o protótipo |
| `TerraDaGaroa.Prototype.MapSetup` | Alvo faltando e porta na fronteira entre zonas |
| `TerraDaGaroa.Prototype.WalkTheStreet` | Rua intransitável, câmera que não aparece, teclas `V` e `M` que não respondem |
| `TerraDaGaroa.Prototype.SameRouteInEverySetup` | Percurso ou alvo impossível em A ou B. Joga o mapa inteiro quatro vezes, A e B com as duas miras, e derruba os cinco alvos com teclas e mouse simulados |

Para rodar só uma parte, use `-Filter` com o começo do nome, e `+` entre os nomes:

```powershell
.\Scripts\Invoke-Tests.ps1 -Filter 'TerraDaGaroa.Sound+TerraDaGaroa.Enemy'
```

Os números T01 a T36 citados nas mensagens estão em [AI/TESTS](AI/TESTS.md).

### Partidas em série

Um robô joga o mapa da criatura várias vezes e conta quantas ganha. Não aprova nem reprova nada, por isso fica fora da suíte. Use depois de mexer nos números de `DA_Creature` ou `DA_Noise`:

```powershell
.\Scripts\Invoke-Tests.ps1 -Filter TDGLong.Creature.WinRate -ExtraArguments '-TDGGait=1 -TDGFrom=1 -TDGCount=20'
```

`TDGGait` é o jeito de andar: 0 passo leve, 1 andando, 2 correndo, 3 escolhendo pelo que ouve. `TDGFrom` é a primeira semente. Para testar um número sem mexer no asset, acrescente `-TDGSet=HuntSpeed:400`.

O placar fica no log, uma linha `PARTIDA` por partida e uma `RESULTADO` no fim:

```powershell
Select-String -Path .\Saved\Automation\*\editor.log -Pattern 'RESULTADO jeito' | Select-Object -Last 1
```

### Como escrever

- Arquivos em `Source/TerraDaGaroa/Tests/`, dentro de `#if WITH_DEV_AUTOMATION_TESTS`.
- Nome: `TerraDaGaroa.<Sistema>.<Comportamento>`.
- Teste regras, não a engine. Regra que recebe valores e devolve valores é testável sem mapa, então prefira escrever assim o cálculo de direção e a escolha de zona de câmera.
- Todo bug corrigido em regra de gameplay ganha um teste.

## Verificação manual antes de integrar na `main`

- [ ] `Build-Project.ps1` compila sem erro.
- [ ] `Build-Project.ps1 -Target Game` compila sem erro. Detecta código que só funciona dentro do editor.
- [ ] `Invoke-Tests.ps1` passa.
- [ ] O mapa alterado abre e roda em Play sem erros em vermelho no Output Log.
- [ ] `git status` mostra apenas arquivos esperados.

## Regressão

Registre aqui o que o teste automatizado não cobre: passos, resultado esperado e origem do problema.

| Caso | Como verificar | Origem |
|---|---|---|
| Imagem nativa em Windows com escala | Com escala de 125%, abrir o jogo em tela cheia e conferir que a imagem não está borrada | A Unreal desliga a resolução nativa por padrão. Ver [D-014](DECISIONS.md) |
| Som da criatura | Jogar `L_Prototype_Creature` com fone. Dá para dizer de que lado e a que distância ela está? Nenhum teste escuta: eles só conferem volume, lado e abafamento | Os sons são provisórios |
| Avisos vermelhos na tela | Abrir o pacote Development sem parâmetros e percorrer o mapa. Nenhum aviso da engine deve aparecer | O excesso de luzes com sombra só foi notado em uma imagem do pacote |

## Playtests

**Protocolo de movimento e mira (fases 1 e 2b)**

Compara os controles A e B, com a mesma câmera fixa e a mira pelo corpo. Use uma versão em que a tela mostre "Mira: pelo corpo" ([D-016](DECISIONS.md)).

**Fique no mapa que abre com o jogo.** Ele está no estilo Limpo, igual às versões anteriores. A rua (tecla `M`) serve para avaliar o visual e não grava medições.

**Com participantes de fora, não use a tecla `T`.** Duas miras vezes dois controles dariam quatro partidas por pessoa, cansativas e difíceis de comparar. A trava serve para a equipe comparar antes.

Teclado e mouse. Convide pessoas de fora do desenvolvimento. Não explique nada além das teclas, que aparecem na tela.

1. Abra o jogo de novo para cada participante. Cada abertura vira uma `sessao` nos dados.
2. Escolha a primeira opção com `1` ou `2`, seguindo a tabela abaixo.
3. Diga apenas: "derrube os alvos que encontrar e use o interruptor da última sala". O tempo conta sozinho.
4. Aperte `R` para voltar ao início, troque a opção e repita.
5. Faça as quatro perguntas: onde você se perdeu? Quando o personagem não fez o que você queria? Em que momento você não entendeu em quem estava mirando? Qual versão causou mais tensão e qual causou mais irritação?

| Participante | Ordem |
|---|---|
| Ímpar (1, 3, 5...) | A, B |
| Par (2, 4, 6...) | B, A |

Use um número par de pessoas, para as duas ordens pesarem igual. A ordem muda porque quem repete o percurso já conhece o caminho, e a última opção sempre pareceria melhor.

**Antes do primeiro participante,** combine com a equipe o que pesa mais na escolha: tensão, conforto ou precisão. Decidir isso depois de ver os números abre espaço para escolher o critério que favorece a opção preferida.

**Dados:** `Saved/Playtests/playtest_mira_v2.csv`, dentro da pasta do jogo. Cada linha é um percurso, sem nada que identifique a pessoa. Ignore linhas com `concluido` igual a 0. As partidas da Fase 1 ficaram em `playtest.csv`, e as da trava automática, em `playtest_mira.csv`, com menos colunas.

| Coluna | O que revela |
|---|---|
| `build` | Commit do pacote, o mesmo de `versao.txt`. Compare só linhas da mesma build |
| `inversoes_apos_corte` | O sinal mais direto de desorientação |
| `mira` | `corpo` ou `trava`. Compare só linhas com a mesma mira |
| `disparos`, `acertos` | Pontaria e desperdício de tiros |
| `acertos_cabeca` | Se a pessoa arrisca o ajuste fino do mouse |
| `facadas`, `facadas_certas` | Noção de distância em cada câmera |
| `facadas_fortes` | Quantas das facadas foram com carga |
| `alvos_derrubados` | Se a pessoa percebeu os cinco alvos |
| `tempo_ate_acerto_ms` | Média entre erguer a arma e o primeiro acerto. Vazio se não houve acerto |
| `disparos_fora_do_quadro` | Tiros que bateram em um ponto que a câmera não mostrava |
| `toques_do_alvo` | Vezes em que o alvo que avança alcançou a pessoa |

**Cuidado ao comparar:** quem mira na cabeça gasta menos tiros e demora mais, então olhe `disparos` e `tempo_ate_acerto_ms` juntos. Com a trava, quase todo tiro acerta e `acertos` diz pouco. E `disparos_fora_do_quadro` só olha os limites da tela: um ponto atrás de um pilar conta como visível.

**Antes de convidar alguém,** jogue você mesmo as duas opções e ajuste os valores em `DA_Locomotion`, `DA_Pistol`, `DA_Knife` e `DA_KnifeHeavy`, e os limites da mira no componente `Combat` de `BP_PrototypeCharacter`. Um controle ruim por falta de ajuste não diz nada sobre o esquema de controle.

**Relatório curto:** build testada, participantes sem dados pessoais, observações, decisão (manter, revisar ou descartar).

**Partida da criatura (Fase 2c, entrega 1)**

É uma partida da equipe, antes de chamar pessoas de fora. Gere uma build que abre direto no mapa:

```powershell
.\Scripts\New-Package.ps1 -StartMap L_Prototype_Creature
```

Abra a build uma vez e feche: só na primeira abertura, a engine compila shaders em segundo plano, por uns 30 s neste computador. Use fone e clique na janela do jogo antes de começar, porque sem foco ele fica mudo. Jogue duas ou três partidas com o painel fechado e só depois abra com `P`. Responda:

1. Dá para saber onde ela está só pelo som?
2. Fechar porta vale a pena?
3. O primeiro encontrão parece justo?
4. A TV serve para alguma coisa?

Se algo parecer errado, anote a semente do painel. Abra o console com a tecla à esquerda do `1`, digite `TDG.Seed <número>`, feche e aperte `R` para repetir o mesmo sorteio. Para voltar a sortear, use `TDG.Seed 0`. As linhas `Criatura;` do log, em `Saved/Logs/` dentro da pasta do jogo, contam o que ela ouviu e por que mudou de estado.

## Medição de desempenho

Cada mapa do protótipo tem um modo que percorre três câmeras fixas em 360 e em 270 linhas, com o estilo do mapa, grava um CSV e uma imagem por passo e fecha o jogo em cerca de um minuto. No pacote Development:

```powershell
.\TerraDaGaroa.exe -TDGBench=nome -ResX=1920 -ResY=1080 -fullscreen
```

Para medir a rua, ponha o mapa logo depois do nome do jogo: `L_Prototype_Street`. Para medir outro estilo, acrescente `-TDGStyle=DA_Style_Soft`.

Os arquivos vão para `Saved/Benchmarks/nome/`. Meça na tomada, sem outros programas pesados, e repita: duas medições que divergem mais de 10% não valem. Se divergirem, compare `GameThreadTime`: quando ele dobra junto com a GPU em uma cena parada, a causa é outro programa, não o jogo. Um vídeo no navegador também multiplica o tempo de GPU, e aí `GameThreadTime` quase não muda: meça o `L_Prototype_Camera` junto e compare com a tabela da [D-017](DECISIONS.md).

## Imagens de cada câmera

O teste do percurso também fotografa cada enquadramento com o personagem dentro e a mira em cada alvo (`mira_*.png`). Use depois de mexer em câmera, luz, obstáculo ou interface. Na linha de comando do `UnrealEditor.exe`, com o editor fechado:

```text
TerraDaGaroa.uproject -game -fullscreen -ResX=1920 -ResY=1080 -TDGShots -ExecCmds="Automation RunTests TerraDaGaroa.Prototype.SameRouteInEverySetup;Quit"
```

As imagens vão para `Saved/Shots/`.

Para a rua, troque o nome do teste por `TerraDaGaroa.Prototype.WalkTheStreet` e acrescente `-UseFixedTimeStep -FPS=30`. Ele fotografa dez vezes por segundo enquanto o personagem corre pelas três câmeras e troca de estilo. Compare quadros vizinhos para ver tremor, distorção e sombras.

## Avaliação do visual

Para a equipe aprovar o estilo ([D-017](DECISIONS.md)). Abra o jogo em tela cheia e aperte `M` para ir à rua.

1. Ande pelas três câmeras no estilo PS1. Dá para achar os três alvos sem procurar?
2. Mire em cada um. O tremor atrapalha?
3. Troque com `V` e repita. Alguém preferiu o Suave por cansaço na vista?
4. A rua transmite o clima do jogo? O que está sobrando ou faltando?

Decidam: 360 ou 270 linhas, PS1 ou Suave como padrão, paleta e 64 px por metro.

## Critérios de validação

Um sistema só é `Implementado e validado` quando os critérios de aceite de [GAMEPLAY_SYSTEMS.md](GAMEPLAY_SYSTEMS.md) foram verificados de fato, com data ou commit. Compilar não é validar.
