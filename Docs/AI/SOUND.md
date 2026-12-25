# Som e clima

> **No código desde 24/12/2026:** a regra, as salas, as portas, a TV, a chuva forte, os trovões e o que o jogador ouve. O telefone entrou em 25/12/2026. [Superfícies](#superfícies-m2) vem na segunda parte do M2. Os números são pontos de partida, para ajustar jogando.

Para quem programa, faz áudio ou desenha cenário. As outras peças estão em [ARCHITECTURE](ARCHITECTURE.md).

## A regra

Um ruído é ouvido quando o alcance dele vence a distância, as portas no caminho e o barulho de fundo.

```
margem = alcance × audição − caminho − barreiras − ruído de fundo
```

Tudo é medido em metros, para caber na cabeça: "porta fechada custa 6 metros", "chuva forte apaga 9 metros de qualquer som".

**Alcance do ruído**

| Ação | Alcance | Etapa |
|---|---|---|
| Respirar, parado | 1 | M1 |
| Passo leve | 2 | M1 |
| Abrir porta no passo leve | 4 | M1 |
| Porta da rua, fechando sozinha | 4 | M1 |
| Andar | 5 | M1 |
| Abrir porta | 6 | M1 |
| Passo da criatura | 9 | M1 |
| TV ligada | 10 | M1 |
| Correr | 12 | M1 |
| Porta batida | 18 | M1 |
| Chamado da criatura | 28 | M1 |
| Telefone tocando | 30 | M2 |
| Trovão | 30 por uns 2 s | M1 |
| Grito de alerta e aviso de ataque | 40 | M1 |
| Tiro | 60 | M3 |

**Do telefone, no M2:** pegar ou largar o fone, 3; disco girando, 4; tons no fone, 5; estalo do disco, 6; fone caindo, 10. O toque tem 30 m, e não os 20 da proposta: com 20, do escritório ela ouvia só "algum barulho", parava para escutar e não chegava a ir.

O grito e o aviso têm 40 m para vencer o trovão com a janela aberta. Com os 28 m do chamado, o golpe poderia vir sem o jogador ouvir nada antes.

**Audição da criatura:** 1,0 andando; 1,5 parada escutando; 0,8 caçando.

**Barreiras**

| Abertura | Aberta | Encostada | Fechada |
|---|---|---|---|
| Porta | 0 | 2 | 6 |
| Janela | 0 | – | 8 |
| Escada | 3 | – | – |
| Linha de telefone | 2 | – | não passa |

No M1 a porta só fica aberta ou fechada. A encostada e a escada ficam para depois.

**Reação**

| Margem | O que ela faz |
|---|---|
| 0 ou menos | Não ouviu |
| Até 3 m | Para, vira para o som e escuta |
| Até 8 m | Vai investigar |
| Acima de 8 m | Corre até o lugar do ruído |

Nenhuma margem confirma o jogador. Mesmo a mais alta só diz "algo fez barulho ali".

O documento original usava seis faixas, em uma escala de 0 a 100. Quatro bastam, porque cada faixa precisa de uma reação que o jogador consiga distinguir.

## Contas prontas

A planta é a do [protótipo](PROTOTYPE.md#versão-mínima-m1). Ela está parada escutando, com audição 1,5.

| Situação | Conta | Margem | Reação |
|---|---|---|---|
| Correr no escritório, ela no corredor, porta fechada | 12 × 1,5 − 5,4 − 6 − 0 | 6,6 | Investiga |
| O mesmo, porta encostada | 12 × 1,5 − 5,4 − 2 − 0 | 10,6 | Corre até lá |
| O mesmo, porta aberta | 12 × 1,5 − 5,4 − 0 − 0 | 12,6 | Corre até lá |
| Andar no corredor a 2,5 m dela, chuva forte, janela fechada | 5 × 1,5 − 2,5 − 0 − 0 | 5,0 | Investiga |
| O mesmo, janela aberta | 5 × 1,5 − 2,5 − 0 − 7 | −2,0 | Não ouviu |
| Correr no corredor a 2,5 m dela, chuva forte, janela aberta | 12 × 1,5 − 2,5 − 0 − 7 | 8,5 | Corre até lá |
| Bater a outra porta do escritório | 18 × 1,5 − 7,6 − 6 − 0 | 13,4 | Corre até lá |
| O mesmo, durante um trovão | 18 × 1,5 − 7,6 − 6 − 20 | −6,6 | Não ouviu |
| Correr no corredor, ela na recepção | 12 × 1,5 − 6,5 − 0 − 0 | 11,5 | Corre até lá |
| O mesmo, com a TV ligada a 1,4 m dela | 12 × 1,5 − 6,5 − 0 − 8,6 | 2,9 | Para e escuta |
| Andar na rua a 4 m dela, seco | 5 × 1,5 − 4 − 0 − 0 | 3,5 | Investiga |
| O mesmo, com garoa | 5 × 1,5 − 4 − 0 − 2 | 1,5 | Para e escuta |
| O mesmo, com chuva moderada | 5 × 1,5 − 4 − 0 − 5 | −1,5 | Não ouviu |
| Tiro no escritório, tempestade, janela aberta | 60 × 1,5 − 5,4 − 6 − 11 | 67,6 | Corre até lá |

Posições usadas, em metros: ela em (9, 2) no corredor, você em (12, 6) no escritório e a porta batida em (9, 8). No corredor, você fica em (11,5, 2). Nas linhas da TV, ela está em (2, 4), você em (8, 2) e a TV em (1, 5).

As três linhas da rua mostram a regra ao ar livre. No M1 a criatura não sai do prédio.

## Do ruído ao indício

"Indício" é o que a criatura fica sabendo. A palavra evita confusão com as pistas da investigação.

**Diagrama: percepção**

```mermaid
flowchart TD
  N["Ruído: lugar, alcance, tipo"] --> S{"Mesma sala?"}
  S -- sim --> L["Caminho em linha reta"]
  S -- não --> P["Menor caminho pelas aberturas"]
  L --> M["Margem"]
  P --> M
  B["Ruído de fundo na sala dela"] --> M
  E["Audição no estado atual"] --> M
  M -- "0 ou menos" --> X["Descarta"]
  M -- "maior que 0" --> I["Indício: lugar aproximado, incerteza, hora, força"]
```

- **Na mesma sala,** ela sabe o lugar com erro. O erro vai de 3 m, no limite da audição, a 0,3 m, bem perto: `erro = maior entre 0,3 e (3 − margem ÷ 3)`.
- **O lugar imaginado fica a pelo menos 45 cm das paredes.** Mais perto que isso, o chão livre mais próximo podia ser o do outro lado, sem caminho até lá, e ela desistia de um ruído que tinha ouvido.
- **Em outra sala,** ela só sabe de qual porta veio o som. Vai até a porta, escuta de novo e só então entra.
- **Na própria porta,** o ruído parece vir do outro lado. Quem abre a porta da sala em que ela está a chama até a porta.
- **Pela linha de telefone,** o som entra por um fone e sai no outro. Para ela, um passo na calçada parece vir do aparelho da sala, e não da rua. Ela volta a conferir o aparelho.
- **O tipo do ruído** só é reconhecido com margem de 3 m ou mais. Abaixo disso é "algum barulho".
- **Quem fez o ruído nunca é informado.** O sistema de som usa um número interno para a criatura não ouvir a si mesma, e esse número não sai dele.

## Salas e aberturas

Cada cômodo é uma caixa. Cada porta, janela, escada ou linha telefônica é uma **abertura**, que liga duas salas e cobra uma perda em metros.

**Diagrama: propagação sonora**

```mermaid
flowchart LR
  Rua -- "porta da rua: 6" --- Recepcao["Recepção"]
  Recepcao -- "vão aberto: 0" --- Corredor
  Corredor -- "porta: 6" --- Escritorio["Escritório"]
  Escritorio -- "porta: 6" --- Servico["Área de serviço"]
  Servico -- "porta: 6" --- Recepcao
  Rua -. "janela: 8, só passa som" .- Corredor
```

```
ao receber um ruído:
    para cada abertura da sala do ruído:
        custo = distância até ela + perda
    da abertura mais barata para a mais cara:
        se custo > alcance × maior audição: parar
        para cada outra abertura da sala seguinte:
            custo novo = custo + distância + perda, se for menor
    para cada criatura: menor custo até ela, e por qual abertura chegou
```

Isso é a busca de Dijkstra sobre as aberturas. O protótipo tem 5 salas e 6 aberturas, então cada ruído custa poucas dezenas de somas.

- **Caminho do som não é caminho de andar.** A janela deixa passar som, mas não a criatura.
- **Uma abertura tem duas pontas.** Em uma porta, elas ficam no mesmo lugar. Em uma escada ou linha telefônica, não.
- **Sem cache no começo.** Ele passa a valer com muitas aberturas ou muitos ruídos por segundo, e a medição é quem decide. Aí se guarda a distância entre salas e se refaz a conta quando uma porta mexe.

**Alternativas avaliadas**

| Opção | O que acerta | O que erra | Custo |
|---|---|---|---|
| Esfera de alcance | Simples | Atravessa parede | Mínimo |
| Raio até a criatura | Parede bloqueia | Ignora a porta aberta ao lado | Um raio por criatura |
| Audição nativa da Unreal | Pronta, com depurador | Linha reta, ignora parede e entrega o autor do som | Mínimo |
| Volumes com nível de som | Fácil de desenhar | Não soma o caminho | Baixo |
| **Salas e aberturas** | Contorna, soma e diz a porta | Exige marcar salas; fraca em área aberta | Baixo |
| Acústica física | Realista | Cara e difícil de explicar | Alto |

Splinter Cell: Blacklist e Thief usaram salas ligadas entre si para o som. Fontes em [RESEARCH](RESEARCH.md).

## Clima

A chuva não é um multiplicador. É um ruído que nasce na rua e entra pelas aberturas, como qualquer outro.

```
fundo da sala = nível da chuva − perdas até a rua − 2 m por sala atravessada
```

| Clima | Nível na rua | Corredor, janela fechada | Corredor, janela aberta |
|---|---|---|---|
| Seco | 0 | 0 | 0 |
| Garoa | 2 | 0 | 0 |
| Moderada | 5 | 0 | 3 |
| Forte | 9 | 0 | 7 |
| Tempestade | 13 | 3 | 11 |
| Trovão | 30 | 20 | 28 |

O M1 só tem dois climas: seco, ou chuva forte com trovões. Os outros são propostas. **A porta da rua também conta,** mas por pouco tempo: aberta, com a janela fechada, ela deixa entrar 7 na recepção e 5 no corredor. Como ela se fecha sozinha ([D-024](../DECISIONS.md#d-024-a-porta-da-rua-se-fecha-sozinha)), quem quer a chuva dentro do prédio precisa abrir a janela.

- **O fundo é calculado a cada ruído,** pelo mesmo caminho das portas. Não precisa guardar o resultado: na [medição](ARCHITECTURE.md#desempenho), todo o som custou 0,005 ms por quadro.
- **Com mais de um barulho de fundo, vale o mais alto.** Eles não se somam.
- **Chuva e trovão nunca viram indício.** Ela não vai até a janela porque está chovendo.
- **Fontes de fundo locais** usam a mesma peça: TV, rádio, calha, telhado de zinco, vazamento. Perto delas, a criatura ouve menos.
- **Uma fonte que se liga atrai uma vez.** Cada vez que a TV é ligada, a criatura pode ir até ela. Depois de conferir, a TV só encobre os passos por perto. Sem isso, a atração não acabaria nunca.
- **Neblina não entra na conta.** Ela só vale para criaturas que enxergam.
- **O relâmpago vem 2 s antes do trovão,** que encobre por mais 2 s. É o aviso para o jogador preparar a ação barulhenta. O primeiro vem entre 6 e 12 s de partida, e os outros, de 12 a 25 s depois de cada trovão.
- **O clarão aparece em qualquer cômodo e é um só,** sem piscar, por causa de quem tem fotossensibilidade.
- **O clima não muda durante uma partida do M1.** Diminuir aos poucos, em cerca de 10 s, vem no M2, com a chuva que para. Ruídos antigos nunca são reavaliados, então trocar o clima não faz a criatura trocar de estado (T22).

**Por que não usar os multiplicadores do documento original** (de 100% a 25%): eles cortariam o tiro e o passo por igual e valeriam também dentro de casa. Somar metros resolve os dois casos sem exceção.

**A chuva ajuda e atrapalha**

| Ajuda o jogador | Atrapalha o jogador |
|---|---|
| Esconde passos na rua | Esconde os passos da criatura |
| Com a janela aberta, esconde passos dentro | No M2, molha o sapato: cada passo ganha 2 m de alcance por 20 s |
| O trovão cobre uma ação barulhenta | No M2, ela acaba, e a cobertura some |

Na [simulação](PROTOTYPE.md#simulação-antes-do-código), a chuva com janela aberta ajudou quem corria e prejudicou quem andava com cuidado. Por isso o chamado da criatura precisa vencer a chuva.

## O que o jogador ouve

A mesma conta decide a audição da criatura e o volume no fone. Se as duas divergirem, a regra deixa de ser justa.

- **Um evento, dois destinos.** O passo toca o som e emite o ruído no mesmo lugar do código.
- **O volume sai da margem, não da engine.** Com câmera fixa, a Unreal mediria a distância a partir da câmera. `UTDGEarComponent` desliga essa atenuação e usa a nossa conta, com o ouvido no personagem e audição 1.
- **Volume cheio só com 28 m de margem,** que é o chamado dela ao pé do ouvido. Assim a distância se ouve em todo o caminho, e não só no fim dele.
- **Porta fechada abafa:** corta o que passa de cerca de 1.000 Hz. A janela fechada, de 800 Hz.
- **A chuva é uma gravação só,** a da rua. O jogo a abafa conforme as portas e a janela. Com tudo fechado, sobra um fio de som, para o jogador saber que ainda chove.
- **A chuva também esconde a criatura do jogador,** na mesma medida em que o esconde dela.
- **De outra sala,** o som vem da abertura por onde chegou, como para a criatura.
- **Esquerda e direita são as da tela,** medidas a partir do personagem. A menos de 1,5 m, o som vai para o centro.
- **O jogo fica mudo sem foco.** É o padrão da Unreal: clique na janela antes de julgar o som.

## Superfícies (M2)

Uma tabela única por piso e jeito de andar. Não há multiplicador, então nada é contado duas vezes.

| Piso | Leve | Andar | Correr |
|---|---|---|---|
| Carpete | 1 | 3 | 8 |
| Comum | 2 | 5 | 12 |
| Água | 4 | 8 | 15 |
| Caco de vidro | 6 | 10 | 18 |

## Sons do protótipo

São doze, todos já no jogo. São provisórios, feitos por script até chegarem os do Felipe, e as fontes estão em `Art/Creature/`.

| Som | Situação |
|---|---|
| Passo leve, andando e correndo | Prontos |
| Porta abrindo e porta batendo | Prontos |
| TV | Pronto |
| Passo, chamado, grito de alerta e aviso de ataque da criatura | Prontos |
| Chuva e trovão | Prontos |

O grito de alerta não estava na lista inicial. Ele avisa que a caça começou, e por isso precisa ser diferente do chamado. A chuva abafada saiu dela, porque o jogo já abafa a da rua.

**Para trocar um som:** importe o WAV e escolha-o no tipo de ruído, no asset `DA_Noise`. Não mexa no volume do arquivo para compensar distância: quem cuida disso é a conta.

## Para quem desenha o cenário

- Uma caixa por cômodo. Toda abertura encosta em exatamente duas caixas.
- Toda sala interna tem pelo menos duas saídas por onde se anda.
- A TV fica longe do caminho principal. Se ela estiver na rota, distrair não abre passagem.
- Uma janela no ponto de passagem mais tenso dá ao jogador uma escolha: abrir e se cobrir, ou ouvir a criatura.
- Em cada enquadramento, o jogador vê ou ouve a criatura antes de ela chegar perto.

Um teste automático confere as duas primeiras regras (T31 em [TESTS](TESTS.md)).

## Limites conhecidos

- **Área aberta:** a rua inteira é uma sala só, com som em linha reta. Serve para um quarteirão pequeno.
- **Não é física.** Na realidade, a chuva reduziria o alcance de outra forma. Aqui vale o que o jogador consegue aprender.
- **Eco e absorção** ficam só no áudio, sem efeito na criatura.
