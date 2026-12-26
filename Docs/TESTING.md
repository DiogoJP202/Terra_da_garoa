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
| `TerraDaGaroa.Interaction.*` | Seleção de alvo errada, foco que pula entre dois objetos, interação através da parede, porta que só funciona em uma opção |
| `TerraDaGaroa.Combat.*` | Golpe que atravessa parede ou passa do alcance, disparo antes da hora, facada forte sem carga ou sem empurrão, alvo que avança sem parar ou não volta ao lugar |
| `TerraDaGaroa.Aim.*` | Cursor que passa do limite ou vai para o lado errado, tiro que segue o chão, cabeça que não vale mais, trava no alvo errado, troca para o lado errado, personagem que anda mirando, dano diferente entre opções |
| `TerraDaGaroa.Playtest.*` | Dados de playtest incompletos ou contados em dobro |
| `TerraDaGaroa.Visual.*` | Pixels de tamanhos diferentes, estilo que não chega à imagem ou aos materiais |
| `TerraDaGaroa.Body.*` | Pé que escorrega, corpo que pula de uma pose para outra, mapa sem o boneco, arma que não aponta para a mira, tecla `B` que não troca o corpo |
| `TerraDaGaroa.Art.*` | Asset fora das regras de [ART_PIPELINE](ART_PIPELINE.md), personagem 100 vezes maior, de lado, do avesso, cinza ou com a caminhada fora do ponto, zona sem câmera, mapa sem estilo e luz que perderia a sombra por excesso de vizinhas |
| `TerraDaGaroa.Sound.*` | Som que atravessa parede ou ignora porta, TV que não encobre, passo com alcance ou tamanho errado, giro que apaga o barulho de quem anda, porta com mola que não se fecha ou que se fecha em alguém, jogador ouvindo por uma conta diferente da criatura |
| `TerraDaGaroa.Enemy.*` | Estado errado para cada ruído, memória que não enfraquece, ataque sem aviso ou através da parede, primeiro encontrão sem folga |
| `TerraDaGaroa.Weather.*` | Chuva que não encobre ou encobre demais, trovão sem relâmpago antes, chamado da criatura que se perde na chuva |
| `TerraDaGaroa.Creature.*` | Criatura que sabe onde o jogador está, trava em porta, desiste sem motivo, sai do prédio, pega quem já está na rua, procura para sempre, muda de ideia a cada ruído ou ataca sem que dê para ouvir |
| `TerraDaGaroa.Creature.Match.*` | Partida que não dá para ganhar ou perder, que não recomeça, que acaba sem o documento ou antes de o jogador sair do prédio, que muda com a câmera, que não se repete com a mesma semente ou que é registrada errado |
| `TerraDaGaroa.Phone.*` | Telefone que ninguém atende ou que toca para sempre, disco que erra o número, dedo fora do furo, teclas de andar que não voltam, bilhete que não bate com os ramais, objeto que não dá para alcançar, puzzle que não dá para vencer |
| `TerraDaGaroa.Inventory.*` | Item que some, se duplica ou é gasto pela metade, combinação sem espaço para o resultado, item essencial descartado |
| `TerraDaGaroa.Documents.*` | Papel repetido, papel lido que volta a ser novo |
| `TerraDaGaroa.Inspection.*` | Objeto que sai do quadro, pista que se revela sozinha, sobras ao reabrir |
| `TerraDaGaroa.Interface.*` | Tecla presa, jogo que continua pausado, mouse solto, tela borrada |
| `TerraDaGaroa.Health.*` | Morte repetida, curativo gasto à toa, captura logo depois de ser solto |
| `TerraDaGaroa.Save.*` | Save perdido quando uma gravação falha, item que reaparece no mapa, estado que volta pela metade |
| `TerraDaGaroa.Puzzles.*`, `TerraDaGaroa.Environment.*` | Recompensa em dobro, gaveta que entrega duas vezes, tranca que não segura o jogador ou não explica por quê |
| `TerraDaGaroa.Foundation.*` | Demonstração que não dá para terminar. Um robô a joga inteira pelo teclado, uma vez sem ser pego e outra sendo pego, caindo e voltando do registro |
| `TerraDaGaroa.Architecture.FoldersStayApart` | Pasta que inclui o que não deve: o som conhecendo o jogo, a criatura conhecendo o jogador, código definitivo usando o protótipo |
| `TerraDaGaroa.Prototype.MapSetup` | Alvo faltando e porta na fronteira entre zonas |
| `TerraDaGaroa.Prototype.WalkTheStreet` | Rua intransitável, câmera que não aparece, teclas `V` e `M` que não respondem |
| `TerraDaGaroa.Prototype.SameRouteInEverySetup` | Percurso ou alvo impossível em A ou B. Joga o mapa inteiro quatro vezes, A e B com as duas miras, e derruba os cinco alvos com teclas e mouse simulados |

Para rodar só uma parte, use `-Filter` com o começo do nome, e `+` entre os nomes:

```powershell
.\Scripts\Invoke-Tests.ps1 -Filter 'TerraDaGaroa.Sound+TerraDaGaroa.Enemy'
```

Os números T01 a T39 citados nas mensagens e nos documentos estão em [AI/TESTS](AI/TESTS.md).

### Partidas em série

Um robô joga o mapa da criatura várias vezes e conta quantas ganha. Não aprova nem reprova nada, por isso fica fora da suíte. Use depois de mexer nos números de `DA_Creature` ou `DA_Noise`:

```powershell
.\Scripts\Invoke-Tests.ps1 -Filter TDGLong.Creature.WinRate -ExtraArguments '-TDGGait=1 -TDGFrom=1 -TDGCount=20'
```

`TDGGait` é o jeito de andar: 0 passo leve, 1 andando, 2 correndo, 3 escolhendo pelo que ouve. `TDGFrom` é a primeira semente. Para chover, acrescente `-TDGRain`. Para o robô abrir a janela do corredor no caminho, `-TDGWindow`. Para tirar a mola da porta da rua, `-TDGSpring=0`; outro número muda quantos segundos ela espera aberta. Para testar um número sem mexer no asset, `-TDGSet=HuntSpeed:400`.

**No mapa do telefone,** acrescente `-TDGPhoneMap`. `-TDGCall=2131` faz o robô discar esse ramal antes de entrar, `-TDGWaits` faz com que ele fique no fone até alguém atender, e `-TDGNote` o manda buscar o bilhete antes. Cada partida ganha uma linha `LIGACAO`, com os segundos em que o telefone tocou, foi atendido e ela saiu daquele cômodo.

Para ler uma partida por dentro, `-TDGEvents` escreve no log tudo o que aconteceu nela, em linhas `ACONTECEU`.

O placar fica no log, uma linha `PARTIDA` por partida e uma `RESULTADO` no fim. Se `sem_fim` não for zero, o robô ficou parado em algum lugar, e essas partidas não contam:

```powershell
Select-String -Path .\Saved\Automation\*\editor.log -Pattern 'RESULTADO jeito' | Select-Object -Last 1
```

**Ela nunca fica presa?** Este, sim, aprova ou reprova. São partidas de 6 minutos de jogo, com alguém fazendo barulho ao acaso. Use depois de mexer no mapa, nas portas ou na navegação. Cada partida leva quase um minuto neste computador:

```powershell
.\Scripts\Invoke-Tests.ps1 -Filter TDGLong.Creature.NeverStuck -ExtraArguments '-TDGFrom=1 -TDGCount=5'
```

**O puzzle do telefone continua possível?** O mesmo, no mapa do telefone e com ligações ao acaso. Depois dos 6 minutos, o robô resolve o puzzle por teclas, do bilhete à saída:

```powershell
.\Scripts\Invoke-Tests.ps1 -Filter TDGLong.Phone.StillSolvable -ExtraArguments '-TDGFrom=1 -TDGCount=5'
```

**Dá para terminar a fundação sem ser pego?** Um robô que só se guia pelo que ouve joga a demonstração do início ao fim. Não aprova nem reprova. Use depois de mexer no mapa ou na criatura. O log ganha uma linha `PARTIDA` por jogo, com o fim, o tempo e onde ele foi pego:

```powershell
.\Scripts\Invoke-Tests.ps1 -Filter TDGLong.Foundation.UnseenRate -ExtraArguments '-TDGFrom=1 -TDGCount=4'
```

**O save sobrevive a fechar o jogo?** Rode duas vezes seguidas, com o mesmo nome. A primeira joga e registra. A segunda abre outro processo, continua, confere tudo e apaga o arquivo:

```powershell
.\Scripts\Invoke-Tests.ps1 -Filter TDGLong.Foundation.QuitAndComeBack -ExtraArguments '-TDGSave=Volta'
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
| Leitura das telas | Abrir `L_Prototype_Foundation` em 720p e em 1080p. Ler um papel, a descrição de um item e os controles, sem se aproximar do monitor | Os testes conferem tamanho e foco, mas não se a leitura cansa |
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

### Teste da criatura

Decide se a ideia do jogo continua. As perguntas e os mínimos estão em [AI/PROTOTYPE](AI/PROTOTYPE.md#teste-com-jogadores). Aqui está como aplicar.

**1. Gere a build** que abre direto no mapa:

```powershell
.\Scripts\New-Package.ps1 -Name teste-criatura -StartMap L_Prototype_Creature
```

Abra uma vez e feche: na primeira abertura em um computador, a engine compila shaders em segundo plano, o que já levou 30 s aqui.

**2. Jogue você antes,** com fone, no seco e na chuva. Clique na janela do jogo, porque sem foco ele fica mudo. Não chame ninguém enquanto estas respostas não forem boas:

- Dá para saber onde ela está só pelo som?
- Fechar porta vale a pena?
- O primeiro encontrão parece justo?
- A TV serve para alguma coisa?

**3. Aplique.** Cada pessoa joga nos dois climas, até 3 partidas em cada um:

| Pessoa | Primeiro | Depois |
|---|---|---|
| 1, 3 e 5 | Seco | Chuva |
| 2 e 4 | Chuva | Seco |

Abra o jogo de novo para cada pessoa. Cada abertura vira uma `sessao` nos dados. Ele começa sempre no seco. Ao terminar, feche com `Alt+F4`: a partida em andamento também é gravada.

A tela mostra só as teclas de quem joga. As suas são:

| Tecla | O que faz |
|---|---|
| `C` | Troca entre seco e chuva e recomeça. Avise a pessoa antes, para ela não achar que perdeu |
| `R` | Recomeça no mesmo clima. Fica ao lado do `E`: se a partida recomeçar sozinha, foi ela |
| `P` | Abre o painel. **Deixe fechado durante o teste,** porque ele entrega a resposta |

### Dados da criatura

Ficam em `Saved/Playtests/`, dentro da pasta do jogo, sem nada que identifique a pessoa. `criatura_v1.csv` tem uma linha por partida. `criatura_v1_eventos.csv` conta os acontecimentos de cada partida, em ordem. `sessao` e `partida` ligam os dois. A `sessao` é a data e a hora em que a primeira partida daquela abertura acabou.

| Coluna | O que revela |
|---|---|
| `ultimo_indicio`, `ultimo_indicio_lugar` | O último ruído que ela seguiu, e onde. **É a resposta certa para "por que ela foi até você?"** |
| `ultimo_indicio_margem_cm`, `ultimo_indicio_antes_ms` | O quanto sobrou desse ruído e quanto tempo antes do fim ela o ouviu |
| `ultimo_aviso_antes_ms` | Quanto tempo antes do fim deu para ouvir um grito ou aviso dela. Vazio em uma linha `pego` é morte sem aviso, e não pode acontecer |
| `portas_fechadas`, `janela_aberta`, `tv_ligada` | O que a pessoa usou do cenário |
| `aberturas_no_trovao`, `correndo_no_trovao_ms` | O que a pessoa fez enquanto o trovão encobria |
| `ruidos_ouvidos`, `ruidos_encobertos` | Passos e portas da pessoa que a criatura ouviu, e os que só não ouviu por causa da chuva, do trovão ou da TV |
| `parado_ms`, `leve_ms`, `andando_ms`, `correndo_ms` | Se a pessoa se move com cuidado |
| `com_cuidado`, `batidas` | Portas e janelas mexidas no passo leve e correndo |
| `investigacoes`, `cacadas`, `encontroes` | Quanta pressão houve |
| `clima`, `fim`, `documento`, `tempo_ms` | Seco ou chuva; `ganhou`, `pego`, `recomeçou` ou `saiu`; se já tinha o documento; e a duração |

**Para saber se ela errou o lugar,** compare as linhas `ruído` e `segue` de mesmo número no arquivo de acontecimentos: a primeira diz onde o som nasceu, e a segunda, onde ela imaginou.

**"Porta se fechando sozinha" é a porta da rua,** que tem mola. Ela aparece assim em `ultimo_indicio` e nos acontecimentos, e não entra em `portas_fechadas`, que só conta as que a pessoa fechou.

**O número não prova intenção.** Alguém pode correr no trovão por acaso. Só conte como "usou de propósito" se a pessoa também disser isso na pergunta 5.

**Se algo parecer errado,** anote a `semente` da linha. Abra o console com a tecla à esquerda do `1`, digite `TDG.Seed <número>`, feche e aperte `R` para repetir o mesmo sorteio. Para voltar a sortear, use `TDG.Seed 0`.

### Partida com o telefone

É a primeira parte do M2 e não faz parte do teste com cinco pessoas. Gere a build que abre no mapa dele:

```powershell
.\Scripts\New-Package.ps1 -Name telefone -StartMap L_Prototype_Phone
```

Jogue com fone, no seco e na chuva, e responda:

- Discar com a mão é bom, ou cansa na terceira ligação?
- Só pelo fone, dá para saber que ela atendeu?
- Ficou claro qual ramal ajuda?
- Depois de ligar, entrar ainda dá medo?

No arquivo de acontecimentos, as linhas `bilhete` e `orelhão` contam quando a pessoa leu, discou, foi atendida e largou o fone.

### Partida com o boneco

Não faz parte do teste com cinco pessoas, que continua na build dele. Gere a build:

```powershell
.\Scripts\New-Package.ps1 -Name boneco
```

| Mapa (`M` troca) | O que fazer |
|---|---|
| Protótipo e rua | Andar, correr, girar parado e mirar, nos controles `1` e `2` |
| Prédio da criatura e prédio com telefone | Andar, correr e usar o passo leve (`Ctrl`) |

Depois responda:

- Os pés parecem firmes?
- Com `B`: o corpo que dobra ou o em partes?
- O passo leve, agachado, passa a ideia de silêncio?
- O controle continua igual ao de antes?
- Dá para achar o personagem no escuro?

O teste da criatura e a comparação entre A e B foram preparados com a cápsula. Não misture partidas da cápsula com partidas do boneco na mesma comparação.

### Partida na fundação

É a primeira vez que inventário, save, puzzle e criatura são jogados juntos. Reserve 20 minutos, com fone. Gere a build:

```powershell
.\Scripts\New-Package.ps1 -Name p0-foundation -StartMap L_Prototype_Foundation
```

**Primeira partida: jogue até o fim sem consultar nada.** Anote onde ficou parado e por quanto tempo. É a única vez em que você não sabe o caminho.

**Segunda: procure defeito.**

1. Aperte `Tab` no meio de uma corrida e feche. O personagem não pode continuar andando sozinho.
2. No cadeado, erre o número, saia no meio e volte.
3. Pelo inventário, use a chave antiga na porta do arquivo.
4. Do orelhão, ligue para o depósito antes de entrar.
5. Bata o ponto, seja pego até cair e veja se tudo voltou como estava no registro.
6. Bata o ponto, feche com `Alt+F4`, abra de novo e continue.

**Depois responda:**

- Em que momento você não soube o que fazer?
- Depois de apertar `E`, faltou alguma resposta na tela?
- Dá para usar o inventário com ela por perto, ou ele quebra a tensão?
- Alguém entenderia a foto sem ajuda?
- Ser pego assustou, irritou ou pareceu injusto?
- Os números estão bons? São 40 de dano por captura, 45 de cura e um só ponto de registro.

O que mudar por causa das respostas está em [CODE_GUIDE](CODE_GUIDE.md#onde-mexer-para). Quase tudo é número em asset.

## Medição de desempenho

Cada mapa do protótipo tem um modo que percorre de três a nove câmeras fixas em 360 e em 270 linhas, com o estilo do mapa, grava um CSV e uma imagem por passo e fecha o jogo em um a três minutos. No pacote Development:

```powershell
.\TerraDaGaroa.exe -TDGBench=nome -ResX=1920 -ResY=1080 -fullscreen
```

Para medir outro mapa, ponha o nome dele logo depois do nome do jogo: `L_Prototype_Street`, `L_Prototype_Creature`, `L_Prototype_Phone` ou `L_Prototype_Foundation`. Para medir outro estilo, acrescente `-TDGStyle=DA_Style_Soft`.

O personagem aparece parado no meio de cada imagem, menos na de perto do orelhão, em que o jogo também o esconde. Até a `v0.4.0` ele ficava escondido, e mostrá-lo custou perto de 0,1 ms. Os números dos quatro mapas de protótipo estão na [D-027](DECISIONS.md#d-027-o-passo-manda-na-animação-e-no-ruído), e os da fundação, na [D-036](DECISIONS.md#d-036-cenário-provisório-de-caixas-vestidas).

**Nos mapas da criatura e do telefone,** ela passa a medição inteira caçando, atraída por passos. No do telefone, a sétima câmera é a de perto do orelhão. Para chover, acrescente `-dpcvars="TDG.Weather=1"`. O custo dela está nas colunas `Exclusive/GameThread/` do CSV: `TDGSound`, `TDGCreature`, `Pathfinding` e `CharacterMovement`.

**Com uma tela aberta,** este modo não serve, porque o jogo para. Use o teste `TDGLong.Foundation.ScreenCost`. Ele mede o jogo sem tela, o inventário e a inspeção, parada e girando, e grava em `Saved/Benchmarks/telas/`. No log, as linhas `TDG_CUSTO` dizem a memória antes e depois de abrir as telas 100 vezes, e quanto demora gravar e voltar ao registro:

```powershell
.\TerraDaGaroa.exe -windowed -ResX=1920 -ResY=1080 -ExecCmds="Automation RunTests TDGLong.Foundation.ScreenCost;Quit"
```

Os arquivos vão para `Saved/Benchmarks/nome/`. Meça na tomada, sem outros programas pesados, e repita: duas medições que divergem mais de 10% não valem. **Na bateria, os números triplicam,** e o computador pode sair da tomada no meio da medição sem que nada avise. Se divergirem, compare `GameThreadTime`: quando ele dobra junto com a GPU em uma cena parada, a causa é outro programa, não o jogo. Um vídeo no navegador também multiplica o tempo de GPU, e aí `GameThreadTime` quase não muda: meça o `L_Prototype_Camera` junto e compare com a tabela da [D-027](DECISIONS.md#d-027-o-passo-manda-na-animação-e-no-ruído).

## Imagens de cada câmera

O teste do percurso também fotografa cada enquadramento com o personagem dentro e a mira em cada alvo (`mira_*.png`). Use depois de mexer em câmera, luz, obstáculo ou interface. Na linha de comando do `UnrealEditor.exe`, com o editor fechado:

```text
TerraDaGaroa.uproject -game -fullscreen -ResX=1920 -ResY=1080 -TDGShots -ExecCmds="Automation RunTests TerraDaGaroa.Prototype.SameRouteInEverySetup;Quit"
```

As imagens vão para `Saved/Shots/`.

Para a rua, troque o nome do teste por `TerraDaGaroa.Prototype.WalkTheStreet` e acrescente `-UseFixedTimeStep -FPS=30`. Ele fotografa dez vezes por segundo enquanto o personagem corre pelas três câmeras e troca de estilo. Compare quadros vizinhos para ver tremor, distorção e sombras.

Para o orelhão, `TDGLong.Phone.CloseUpShots`, com `-UseFixedTimeStep -FPS=30`, fotografa a mão discando, quadro a quadro. `TerraDaGaroa.Phone.WithinReach` fotografa cada objeto do mapa do telefone com o texto que o jogador vê. Use depois de trocar a malha da mão, do disco ou dos aparelhos.

## Imagens das telas e dos cômodos

Use depois de mexer em uma tela, em um item ou no mapa da fundação, e sempre no pacote: há defeitos que não aparecem pelo editor. A foto do primeiro item, por exemplo, saía vazia só nele. Leva menos de um minuto e não abre janela:

```powershell
.\TerraDaGaroa.exe -RenderOffscreen -windowed -ForceRes -ResX=1920 -ResY=1080 -TDGShots -TDGShotName=1080 -UseFixedTimeStep -FPS=30 -ExecCmds="Automation RunTests TDGLong.Interface.InventoryShots+TDGLong.Foundation.MapShots;Quit"
```

As imagens vão para `Saved/Shots/`, dentro da pasta do pacote, com nomes `ui1080-*` e `map1080-*`. Os testes conferem pouco: o que vale é olhar uma por uma. `TDGLong.Interface.InventoryByMouse` joga o inventário só com o mouse e também precisa de imagem.

## Avaliação do visual

Para a equipe aprovar o estilo ([D-017](DECISIONS.md)). Abra o jogo em tela cheia e aperte `M` para ir à rua.

1. Ande pelas três câmeras no estilo PS1. Dá para achar os três alvos sem procurar?
2. Mire em cada um. O tremor atrapalha?
3. Troque com `V` e repita. Alguém preferiu o Suave por cansaço na vista?
4. A rua transmite o clima do jogo? O que está sobrando ou faltando?

Decidam: 360 ou 270 linhas, PS1 ou Suave como padrão, paleta e 64 px por metro.

## Critérios de validação

Um sistema só é `Implementado e validado` quando os critérios de aceite de [GAMEPLAY_SYSTEMS.md](GAMEPLAY_SYSTEMS.md) foram verificados de fato, com data ou commit. Compilar não é validar.
