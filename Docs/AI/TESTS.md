# Testes da IA

> **Os testes do M1 e os do telefone já rodam;** a coluna Situação diz como. Os outros são critérios propostos. O nome de cada teste no código está em [TESTING](../TESTING.md).

T01 a T25 vêm do documento original. T26 em diante são novos. O teste com pessoas está em [PROTOTYPE](PROTOTYPE.md#teste-com-jogadores).

**Onde cada teste roda**

| Sigla | Onde | Automático? |
|---|---|---|
| R | Regra pura, sem abrir mapa. Milissegundos | Sim |
| W | Mundo de teste montado em código, como em `Tests/TDGTestWorld.h` | Sim |
| M | Mapa do protótipo, com jogador simulado e semente fixa | Sim |
| P | Pacote, na máquina de referência | Em parte: a medição é por script, a leitura é sua |

As posições usam a planta do [protótipo](PROTOTYPE.md#versão-mínima-m1). Salvo indicação, o clima é seco, as portas estão fechadas e ela está parada escutando em (9, 2).

## M1: som, memória e movimento

| ID | Preparação e pré-condições | Ação | Resultado esperado | Critério | Onde | Situação |
|---|---|---|---|---|---|---|
| T02 Porta fechada reduz o som | Jogador em (12, 6) | Correr | Ela investiga a porta do escritório | Margem 6,6, com erro de até 0,1; lugar do indício é a porta | R, W | Roda |
| T03 Porta aberta transmite mais | T02 com a porta aberta | Correr | Ela caça | Margem 12,6: exatamente 6 a mais que em T02 | R, W | Roda |
| T04 Chuva lá fora não afeta dentro | Os dois no corredor, a 2,5 m; janela fechada | Andar no seco e na chuva forte | Mesma reação | Margem 5,0 nos dois casos | R, W | Roda |
| T05 Trovão cobre um ruído | Porta batida em (9, 8) | Bater com e sem trovão | Sem trovão ela caça; com ele, nada | Margens 13,4 e −6,6 | R, W | Roda |
| T06 Usa o último lugar conhecido | Três ruídos: atrás da porta do escritório, no corredor onde ela está e na rua, pela janela. Jogador longe, em silêncio | Deixar ela investigar | Procura só onde ouviu, não onde o jogador está | 3 pontos no cômodo do ruído; nenhum na rua, onde ela não entra | M | Roda |
| T07 Não segue a posição real | Ela caçando; jogador parado | Mover o jogador sem ruído, 4 vezes | O destino dela não muda | Os destinos são os mesmos da partida em que o jogador ficou parado | M | Roda |
| T08 Memória enfraquece | Um indício com força 8 | Avançar o tempo | Força 4 em 10 s e 2 em 20 s | Esquecido quando passa de 40 s | R | Roda |
| T09 Distração não confirma o jogador | Jogador na rua; ela no corredor | Ligar a TV | Ela investiga a TV | O tipo é "TV"; nunca entra em Ataca | M | Roda |
| T17 Atravessa portas válidas | Ela em cada sala; portas fechadas | Mandar ir à sala vizinha | Abre, faz ruído e passa | Chega em até 15 s; com um objeto bloqueando o vão, desiste e volta à ronda | M | Roda |
| T21 Câmera não muda os sentidos | Mesma semente, duas partidas | Trocar de câmera a cada segundo em uma delas | Partidas iguais | Registros idênticos | M | Roda |
| T22 Clima não faz oscilar | Ela em ronda, sem ruído | Alternar seco e chuva forte a cada 2 s, por 60 s | Ronda normal | Mesmo número de trocas de estado da partida sem alternância | M | Roda |
| T24 Fora da tela é igual | Mesma semente, duas partidas | Deixá-la fora do quadro em uma delas | Partidas iguais | Registros idênticos | M | Roda |
| T25 Cabe no orçamento | Pacote Development, uma criatura, trecho com caça | Medir 60 s | IA dentro da meta | Até 0,5 ms de CPU, meta provisória. GPU continua abaixo de 8 ms | P | Medido em 25/12/2026, no mapa do telefone: 0,27 ms em média, até 0,37 ms em 95% dos quadros, e GPU de 3,9 a 4,8 ms. Na véspera, no da criatura, o mesmo tempo de CPU e GPU de 4,0 a 4,6 ms |
| T26 Todo ataque tem aviso | Ela ao alcance do jogador | Provocar 100 ataques | Aviso antes de cada um | Pelo menos 0,5 s entre aviso e golpe, em todos | W | Roda |
| T27 Nunca fica presa | 20 sementes, 6 min de jogo cada, em tempo acelerado | Jogador simulado faz ruídos ao acaso | Ela circula | Nenhum trecho de 10 s sem sair do lugar fora da escuta e do ataque | M | Roda na suíte com 1 semente e 3 min. Completo, fora dela: 20 de 20 em 25/12/2026, maior parada de 2,2 s |
| T28 O chamado vence a chuva | Chuva forte, janela aberta | Chamar de cada sala vizinha à do jogador, dos cantos mais distantes | O jogador ouve | Margem acima de 0 em todas as combinações. A rua fica de fora: ela não sai do prédio | R, W | Roda. Pior margem: 1,4 m |
| T29 O jogador ouve pela mesma conta | 10 pares de posições | Tocar um som em cada par | Volume segue o caminho | O custo do áudio é igual ao custo da criatura | W | Roda |
| T30 Mesma semente, mesma partida | Jogador simulado com roteiro | Rodar duas vezes | Partidas iguais | Registros idênticos | M | Roda |
| T31 Mapa válido | O mapa do protótipo | Conferir salas e aberturas | Nada solto | Toda abertura toca duas salas; toda sala interna tem duas saídas por onde se anda | M | Roda |
| T32 Dependências | Código-fonte | Ler os `#include` | Nenhum proibido | `Sound/` não inclui outras pastas do jogo; `Enemy/` só inclui `Sound/` e não usa nomes que dariam a posição exata de alguém | R | Roda |
| T33 Primeiro encontrão | Ela em ronda; jogador parado no caminho | Encostar duas vezes | Na primeira, 1,2 s de folga; na segunda, pega | Ninguém é pego durante a folga | W, M | Roda |
| T34 Costume tem piso | Mesmo ruído, no mesmo lugar, 6 vezes, sem resultado | Avaliar a novidade | 1; 0,6; 0,36; 0,3; 0,3; 0,3 | Nunca abaixo de 0,3; volta a 1 em 3 min | R | Roda |
| T37 O aviso vence o trovão | Trovão, tudo aberto; ela em 37 lugares do mapa, o jogador ao alcance do braço dela | Gritar e avisar do golpe | O jogador ouve | Margem acima de 5 m em todos | M | Roda |
| T38 Alcança o que imagina | Cada ponto do prédio, de 50 em 50 cm | Fazer ali um ruído fraco, que ela localiza com erro | Há caminho até o lugar imaginado | Nenhum ponto sem caminho | M | Roda |
| T39 O registro conta a verdade | Partidas com roteiro, no seco e na chuva | Andar, mexer em portas, ligar a TV, correr no trovão, ser pego, ganhar e recomeçar | Cada coluna bate com o que aconteceu | Uma linha por partida; nada gravado durante os outros testes | M | Roda |

**Se T21, T24 e T30 falharem juntos,** o sorteio não está vindo da semente. Resolva T30 primeiro.

## M2: telefone, horários e portas

| ID | Preparação e pré-condições | Ação | Resultado esperado | Critério | Onde | Situação |
|---|---|---|---|---|---|---|
| T13 Nota mudança que pôde perceber | Ela fechou a porta do escritório ao passar | Abrir a porta em silêncio; esperar ela voltar | Investiga as salas vizinhas à porta | Indício do tipo "porta mudou", naquela porta | M | Proposto |
| T14 Não nota o que não conhecia | Porta que ela nunca tocou | Abrir a porta; ela passa | Nada | Nenhum indício novo | M | Proposto |
| T16 Rastro expira | Jogador sai da poça | Andar por 30 s | Passo com 7 m de alcance por 20 s, depois 5 m | Volta ao normal entre 20 e 21 s. Pegada visível só existirá com uma criatura que enxerga | W | Proposto |
| T19 Puzzle continua possível | 20 sementes, 6 min, ela solta | Resolver o puzzle no fim, por teclas: ler o bilhete, pôr o fone no gancho, ligar, pegar o documento e sair | Resolve | O telefone toca e a partida é ganha, com portas e fones de qualquer jeito. Ela sai de cena antes desse fim, porque ser pego é outro teste | M | Roda fora da suíte: 20 de 20 em 25/12/2026, com 148 ligações. Na suíte, uma partida vai do bilhete à saída |
| T35 Telefone une duas salas | Aparelho fora do gancho no serviço e na rua | Fazer ruído em uma ponta | Ouvido na outra | Sem sinal com os dois no gancho | W | Roda |

## Etapas seguintes

| ID | Etapa | Preparação e pré-condições | Ação | Resultado esperado | Critério | Onde |
|---|---|---|---|---|---|---|
| T36 Legenda de som | M3 | Legendas ligadas | Tocar cada som importante | Texto com nome e lado | Aparece sempre que a margem do jogador é maior que 0, e só nesse caso | W |
| T23 Save guarda só o planejado | Ponto seguro (Fase 4) | Portas, itens e criatura fora do padrão | Salvar e carregar | Portas e itens voltam; ela recomeça a ronda | Memória da criatura vazia | W |
| T11 Comunicação pode falhar | M5 | Duas criaturas em salas separadas | Chamar no seco e na tempestade | Chega no seco, não na tempestade | Margens calculadas batem | W |
| T12 Chamado não vira corrente | M5 | Três ouvintes próximos | Um ruído inicial | Um chamado por criatura, no máximo | Nenhum repasse; um só indício por origem | W |
| T20 Diretor não dá posição | M6 | Jogador parado em silêncio | Rodar 10 min | Ele só muda pesos de sala | A única saída é um peso por sala | R, W |

## Depois do TCC

Precisam de visão, sanidade ou de duas criaturas que andam.

| ID | Preparação e pré-condições | Ação | Resultado esperado | Critério | Onde |
|---|---|---|---|---|---|
| T01 Parede opaca bloqueia a visão | Criatura que enxerga; parede entre os dois | Jogador anda a 3 m, atrás da parede | Nenhuma detecção | Medidor em 0 por 10 s | W |
| T10 Reserva única | Dois inimigos e um esconderijo | Mandar os dois ao mesmo tempo | Só um reserva | O outro escolhe outro lugar | W |
| T15 Alucinação não atrai | Som falso só para o protagonista | Tocar a 1 m da criatura | Nada | Nenhum ruído registrado no sistema de som | W |
| T18 Reserva é liberada | Inimigo com reserva | Interromper; depois destruir | Lugar livre | Livre no quadro seguinte, nos dois casos | W |

## O que os testes não provam

- Se dá medo, se é divertido e se o jogador entendeu. Isso é com pessoas.
- Se o som está bem mixado. Isso é com o Felipe e um fone.
- T25 vale só para a máquina de referência.
