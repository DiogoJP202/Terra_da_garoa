# Protótipo: O Último Telefone da Rua

> **A versão mínima (M1) está pronta** e espera o [teste com jogadores](#teste-com-jogadores). A versão expandida é proposta. Teclas e regras estão em [GAMEPLAY_SYSTEMS](../GAMEPLAY_SYSTEMS.md).

## A pergunta

**O jogador entende que o barulho da cidade o esconde, e usa isso de propósito?**

Se a resposta for não, a IA não é o diferencial do jogo, e é melhor saber disso antes de produzir arte.

## Versão mínima (M1)

Madrugada em São Paulo. Você entra em um prédio, pega um documento no escritório e sai. Uma criatura cega ronda lá dentro.

```
y
10 ┌─────────────────┬─────────────┐
   │ Área de serviço │ Escritório  │
 8 │                 P             │
   │                 │   documento │
 6 ├─────P─────┐     │             │
   │ Recepção  │█████│             │
   │ TV        │█████│             │
 3 │           ├─────┴───P─────────┤
 2 │           ○ Corredor          │
 0 ├─────P─────┴─────────────J─────┤
   │ Rua                           │
-6 └───────────────────────────────┘
   0     3     6     9   11  13   16  x (metros)

P porta   ○ vão aberto   J janela   █ parede cheia
```

| Item | Posição | Observação |
|---|---|---|
| Porta da rua | (3, 0) | Fechada no início. Fica aberta 3 s e se fecha sozinha ([D-024](../DECISIONS.md#d-024-a-porta-da-rua-se-fecha-sozinha)) |
| Vão da recepção | (6, 2) | Sem porta |
| Porta do escritório | (11, 3) | Fechada no início |
| Porta de serviço, escritório | (9, 8) | Fechada no início |
| Porta de serviço, recepção | (3, 6) | Fechada no início |
| Janela do corredor | (13, 0) | Abre e fecha; passa som, não passa gente |
| TV | (1, 5) | Liga e desliga |
| Documento | (14, 8) | Interação que já existe |

As salas de dentro formam uma volta, e nenhuma fica sem saída. A criatura não sai do prédio, então a rua é segura.

**Regras do teste**

- Objetivo: pegar o documento e voltar à rua. Ser pego recomeça a partida.
- Sem arma. O jogador anda, corre, anda leve e interage.
- As portas só ficam abertas ou fechadas. A da rua se fecha sozinha; as outras ficam como foram deixadas. O jeito de andar define a força: 4 m de ruído no passo leve, 6 m andando e 18 m correndo.
- A criatura deixa abertas as portas que atravessa.
- Controle B, relativo à câmera. Trocar o controle no meio mediria duas coisas.
- Duas condições: seco, ou chuva forte com trovões. O relâmpago vem 2 s antes de cada trovão. O clima não muda no meio da partida.
- Caixas cinza e estilo Limpo, para a imagem não interferir.
- Sons provisórios feitos por script.

**Fora:** visão, combate, animação, telefone, escada, armário, poça, inventário, legendas de som e arte final.

**O registro** guarda uma linha por partida: o clima, como a pessoa andou, o que usou do cenário e o último ruído que a criatura seguiu. Um segundo arquivo conta a partida passo a passo. As colunas estão em [TESTING](../TESTING.md#dados-da-criatura).

## Teste com jogadores

Cinco pessoas que não conhecem o projeto. Fone obrigatório, sala quieta, uma por vez.

Build, teclas de quem aplica e ordem de cada pessoa estão em [TESTING](../TESTING.md#teste-da-criatura).

**Preparação**
1. Rodar o pacote, não o editor. Conferir volume e fone.
2. Três pessoas começam pelo seco e duas pela chuva. Assim a ordem não decide o resultado.
3. A criatura tem os mesmos valores nas duas partidas. Em Halo, só deixar o inimigo mais resistente já o fez parecer mais inteligente.

**Roteiro, cerca de 20 minutos por pessoa**
1. Dizer só: "Pegue o documento no escritório e volte para a rua. Tem alguém no prédio." Mostrar as teclas.
2. Deixar jogar até 3 tentativas na primeira condição. Não ajudar nem comentar.
3. Fazer as perguntas 1 a 3.
4. Repetir na segunda condição.
5. Fazer as perguntas 4 a 7.

**Perguntas**
1. Por que ela foi até você, da última vez?
2. O que ela consegue perceber?
3. O que você faria diferente?
4. Mudou alguma coisa entre as duas partidas?
5. Você usou algo do cenário de propósito? O quê?
6. Teve algum momento injusto?
7. De 1 a 5, o quanto ela pareceu esperta? E o quanto deu medo?

Não perguntar "a chuva ajudou?" antes da pergunta 4. Isso entregaria a resposta.

**Aceite**

| Critério | Mínimo | Como medir |
|---|---|---|
| Explica certo por que ela foi até ali | 4 de 5 | Pergunta 1, comparada com `ultimo_indicio` no registro |
| Usa porta, janela, TV ou trovão de propósito | 3 de 5 | Pergunta 5, confirmada no registro da segunda partida |
| Nota sozinho que a chuva mudou o jogo | 3 de 5 | Pergunta 4 |
| Nenhuma morte sem aviso | Todas | `ultimo_aviso_antes_ms` no registro e pergunta 6 |

Cinco pessoas mostram problemas grandes de compreensão. Não provam preferência nem permitem estatística, e o texto do TCC deve dizer isso.

**Depois do teste**

| Resultado | Próximo passo |
|---|---|
| Passou | M2, e a equipe decide se o barulho da cidade é a mecânica central |
| Falhou em um critério | Ajustar e repetir com outras pessoas, no máximo duas vezes |
| Falhou de novo | A chuva vira só atmosfera, e a criatura fica mais simples |

## Versão expandida (M2)

É a versão que dá nome ao protótipo. O telefone começou em 25/12/2026, antes do teste com jogadores, porque a criatura segue o toque com ou sem chuva ([D-025](../DECISIONS.md#d-025-o-telefone-antes-do-teste-do-m1)). O resto entra só depois de o M1 passar.

| Novidade | Para que serve |
|---|---|
| Orelhão na rua, telefones na sala de serviço e na recepção | Isca à distância. Fora do gancho, une as duas salas pelo som |
| Trem que passa em horário fixo | Janela previsível para agir |
| Chuva que diminui e para | Acaba com a vantagem de esperar |
| Poça na rua e sapato molhado | Chegar da chuva tem um custo dentro |
| Piso de carpete e caco de vidro | Escolha de caminho |
| Criatura que lembra das portas | A gaveta aberta do documento original, na versão barata |
| Um puzzle do Luiz ligado ao telefone | Investigar rende uma ferramenta |

### Onde pôr o telefone

A proposta original punha o único telefone na recepção. Antes de programar, previ o resultado com um telefone falso, em uma cópia descartável. Depois, repeti com o telefone pronto. O robô, as sementes e os climas são os mesmos em todos os casos, e a margem é o intervalo de 95%.

| O que o robô faz | Previsto | Medido | Margem do medido |
|---|---|---|---|
| Não liga | 42% | 42%, 67 de 160 | 35 a 50 |
| Liga para a recepção, só no seco | 38% | 28%, 22 de 80 | 19 a 38 |
| Busca o bilhete, liga para o serviço e entra logo | 62% | 79%, 127 de 160 | 72 a 85 |
| O mesmo, mas espera no fone até ela atender | – | 77%, 123 de 160 | 70 a 83 |
| Já sabe o ramal, liga para o serviço e entra logo | 82% | 68%, 109 de 160 | 61 a 75 |
| O mesmo, mas espera no fone até ela atender | – | 74%, 118 de 160 | 66 a 80 |

- **O ramal da recepção atrapalha.** É a única entrada, e o toque traz a criatura para onde o jogador precisa passar: 48 das 58 derrotas foram antes de pegar o documento. É a resposta errada do puzzle.
- **O do serviço ajuda mais que o previsto** para quem busca o bilhete antes.
- **Já saber o número poupa a ida ao balcão, mas não aumenta as vitórias.** A previsão dizia o contrário.
- **Quem liga e entra logo pode cruzar com ela.** No seco, em 50 de 80 ligações feitas no começo da partida ela estava fora do serviço, e em 37 passou pela recepção para atender. Entrando logo, 18 partidas acabaram antes do documento. Esperando no fone até ela atender, foram 4.
- **Ela derruba o fone ao chegar.** Na previsão, se o aparelho tocasse até o fim, o robô venceria 98%.
- **Depois de atender, ela fica cerca de 14 s na sala,** na mediana de 135 ligações no seco. Em 1 de cada 6, sai em até 8 s. Os passos na calçada, perto do orelhão, chegam a ela pelo fone e a seguram um pouco mais.
- **Na primeira partida de uma pessoa,** a do desenvolvedor, em 25/12/2026 e no seco, ela saiu 7 s depois de atender. O jogador usava esse tempo para pôr o fone da recepção no gancho, ao lado da porta por onde ela voltou, e foi pego sem o documento.

O robô nunca se esconde. Os números servem para comparar um caso com outro, e não para dizer o quanto o jogo é difícil para uma pessoa.

### O que fica para depois

O Zelador, previsto no documento original, fica para depois do TCC. Ele pede visão, animação e objetos com estado. Em [CREATURES](CREATURES.md), a Vizinha de Cima cumpre o papel de segunda ameaça por uma fração do custo.

**As dez possibilidades do documento original**

| Possibilidade | Onde entra |
|---|---|
| Usar a chuva para cobrir passos | M1, com a janela |
| Ficar em silêncio e evitar pisos barulhentos | M1 e M2 |
| TV como distração | M1 |
| Trovão para mascarar uma ação | M1 |
| Usar uma porta para provocar investigação | M1 |
| Deixar ou evitar rastros de água | M2, como som |
| Atrair uma criatura para a área de outra | M5 |
| Aprender por documentos | M2, com o Luiz |
| Puzzle do telefone | M2 |
| Escapar com informação, sem confronto | M1 |

## Simulação antes do código

Para achar regras ruins cedo, rodei a regra do som em uma simulação em Python, nesta planta. **Os resultados mostram o comportamento das regras, não a diversão.**

**Jogadores simulados**

| Tipo | O que faz |
|---|---|
| Só corre | Vai direto, correndo |
| Só anda | Vai direto, andando |
| Só passo leve | Vai direto, no passo leve |
| Cuidadoso | Anda; para quando ela para; desvia da sala em que a ouviu; recua se ela chega a menos de 5 m; corre se for caçado |

**Quantos escapam,** em 150 partidas por célula, com 1,2 s para fugir no primeiro encontrão:

| Jogador | Seco | Chuva forte, janela fechada | Chuva forte, janela aberta | Seco, TV ligada |
|---|---|---|---|---|
| Só corre | 24% | 24% | 59% | 35% |
| Só anda | 77% | 79% | 82% | 85% |
| Só passo leve | 59% | 58% | 64% | 63% |
| Cuidadoso | 99% | 99% | 52% | 100% |

**O que mudou no desenho por causa dela**

| Achado | Mudança |
|---|---|
| Sem folga, o cuidadoso era pego em 45% das partidas secas, sempre por esbarrão durante a ronda | O primeiro encontrão dá 1,2 s para fugir |
| Com a janela aberta, a chuva escondia a criatura do cuidadoso | Ela ganhou um chamado que vence a chuva |
| Só passo leve é pior que só andar: demora mais, e a ronda alcança | Não é preciso punir o passo leve |
| Correr perde 3 em cada 4 partidas no seco, mas melhora muito com cobertura | A chuva vira ferramenta, como queríamos |

**O chamado resolve?** Em 400 partidas por linha, com um cuidadoso que lembra por 4 s onde a ouviu:

| Condição | Escapa |
|---|---|
| Seco, sem chamado | 99% |
| Chuva forte, janela aberta, sem chamado | 74% |
| Chuva forte, janela aberta, com chamado | 100% |

### Portas que ficam como foram deixadas

As tabelas acima usam portas sempre fechadas, que abrem na hora e com o mesmo ruído. No planejamento do M1, refiz a conta com portas que guardam o estado, levam tempo para abrir e fazem mais ou menos ruído conforme o jeito de andar. São 600 partidas por célula, e a criatura deixa abertas as portas que atravessa.

| Jogador | Seco | Chuva forte, janela aberta |
|---|---|---|
| Só corre | 7% | 58% |
| Só anda | 64% | 92% |
| Cuidadoso | 87% | 97% |
| Cuidadoso que fecha as portas | 87% | 81% |

- **Fechar portas não ajudou o robô.** Ele não sabe aproveitar a porta fechada para fugir, então isso é uma pergunta para quem jogar a primeira build, não uma conclusão.
- **Deixar a porta encostada quase não mudou nada:** o cuidadoso escapa em 83% das partidas no seco e em 97% na chuva. Por isso o M1 só tem porta aberta ou fechada.
- **Se ela fechasse as portas ao passar,** o cuidadoso cairia para 77% no seco. Por isso ela as deixa abertas.

**Limites:** o jogador simulado não erra, não se assusta e ouve sempre certo. A ronda escolhe salas ao acaso. Os números reais serão outros.

## Jogador robô no mapa de verdade

Com o jogo pronto, um robô passou a jogar no mapa, pelas mesmas teclas que você. Ele faz o caminho mais curto e nunca se esconde nem usa a TV. São 60 partidas por célula, com os mesmos sorteios em cada coluna.

| Robô | Seco | Chuva, janela fechada | Chuva, janela aberta |
|---|---|---|---|
| Só corre | 3% | 42% | 15% |
| Só anda | 28% | 33% | 47% |
| De ouvido | 47% | 43% | 57% |
| **Média** | **26%** | **39%** | **39%** |

O de ouvido para quando os passos dela param, pisa leve quando ela está perto e corre quando ela grita. O robô deixa abertas as portas de dentro, e a da rua se fecha sozinha.

- **No seco, a ordem é a que queríamos:** escutar vale mais que andar, e andar vale mais que correr.
- **Para quem anda ou escuta, a janela virou uma escolha que conta.** Somando os dois, são 38% no seco, 38% na chuva com a janela fechada e 52% com ela aberta.
- **Para quem corre, a janela atrapalha:** o desvio custa uns 2 s e mais uma batida de folha. Por isso a média não muda com a janela. Antes da mola, a previsão era que ela subisse de 32% para 48%.

**O que a mola da porta da rua mudou** ([D-024](../DECISIONS.md#d-024-a-porta-da-rua-se-fecha-sozinha)), com o mesmo robô:

| Condição | Anda ou escuta, sem mola | Com mola | Corre, sem mola | Com mola |
|---|---|---|---|---|
| Seco | 38% | 38% | 18% | 3% |
| Chuva, janela fechada | 63% | 38% | 30% | 42% |
| Chuva, janela aberta | 60% | 52% | 22% | 15% |

- **Sem a mola,** a chuva ajudava quem largava a porta da rua aberta, sem ter decidido nada, e abrir a janela não acrescentava.
- **O preço é a fuga.** Na volta é preciso abrir a porta com ela atrás: correndo no seco, 11 das 60 partidas acabam ali. Sem a mola, era 1.
- **Não compare com as tabelas acima.** Lá, o cuidadoso desvia das salas e foge. Aqui, ninguém desvia.
- **Diferenças pequenas podem ser sorte.** Com 60 partidas, o número de cada célula pode variar uns 13 pontos para cima ou para baixo. Com 120, que é o caso de "anda ou escuta", uns 9.

Para repetir, veja [TESTING](../TESTING.md#partidas-em-série).

**O que mudou por causa do robô, das partidas longas e das partidas de verdade,** em 24 e 25/12/2026

| Achado | Mudança |
|---|---|
| Correr sem olhar ganhava mais que andar | Ela passou a correr mais que o jogador: 4,4 m/s, contra 3,6 |
| De 8 ataques a quem corria, 7 erraram, porque ela parava para avisar | O aviso continua com 0,6 s, mas agora ela avisa correndo |
| Abriram a porta da rua a 3 m dela, e ela não se mexeu | Um ruído na porta da sala dela a chama até a porta |
| Com passos na rua, ela trocava de estado a cada passo | Ela fica na porta, escutando, até o barulho parar |
| Depois de um encontrão, ela ignorava quem corresse ao lado | Caçando ou procurando, vale o último ruído que mereça conferir |
| Em 2 horas de jogo simulado, ela desistiu 8 vezes de um ruído ouvido junto da parede, porque o lugar que imaginava caía do outro lado | O lugar imaginado fica a pelo menos 45 cm das paredes. Refeitas as 2 horas, nenhuma desistência |
| Com a janela aberta, um trovão podia encobrir o aviso do golpe | O grito e o aviso passaram de 28 para 40 m de alcance |
| Quem voltava com o documento rente à parede da rua vencia sem sair do prédio | Na saída, só o corpo do jogador conta, e não o alcance das mãos. As partidas do robô foram refeitas |
| Na chuva, bastava largar a porta da rua aberta para ganhar cobertura, e a janela não fazia diferença | A porta da rua se fecha sozinha |
