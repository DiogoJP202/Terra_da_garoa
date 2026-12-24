# Testes da IA

> **Critérios propostos. O M1 está em implementação.** O que já roda está em [TESTING](../TESTING.md). Os 43 testes anteriores ao M1 continuam valendo e são rodados com `.\Scripts\Invoke-Tests.ps1`.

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

| ID | Preparação e pré-condições | Ação | Resultado esperado | Critério | Onde |
|---|---|---|---|---|---|
| T02 Porta fechada reduz o som | Jogador em (12, 6) | Correr | Ela investiga a porta do escritório | Margem 6,6, com erro de até 0,1; lugar do indício é a porta | R, W |
| T03 Porta aberta transmite mais | T02 com a porta aberta | Correr | Ela caça | Margem 12,6: exatamente 6 a mais que em T02 | R, W |
| T04 Chuva lá fora não afeta dentro | Os dois no corredor, a 2,5 m; janela fechada | Andar no seco e na chuva forte | Mesma reação | Margem 5,0 nos dois casos | R, W |
| T05 Trovão cobre um ruído | Porta batida em (9, 8) | Bater com e sem trovão | Sem trovão ela caça; com ele, nada | Margens 13,4 e −6,6 | R, W |
| T06 Usa o último lugar conhecido | Corrida ouvida em (12, 6); depois o jogador vai para a área de serviço, sem ruído | Deixar ela investigar | Procura no escritório, não na área de serviço | Até 3 pontos, todos na sala do indício | M |
| T07 Não segue a posição real | Ela caçando; jogador parado | Mover o jogador sem ruído, 4 vezes | O destino dela não muda | Todo destino tem um indício ligado a ele, dentro da incerteza | M |
| T08 Memória enfraquece | Um indício com força 8 | Avançar o tempo | Força 4 em 10 s e 2 em 20 s | Esquecido quando passa de 40 s | R |
| T09 Distração não confirma o jogador | Jogador na rua; ela na recepção | Ligar a TV | Ela investiga a TV | O tipo é "TV"; nunca entra em Ataca | M |
| T17 Atravessa portas válidas | Ela em cada sala; portas fechadas | Mandar ir à sala vizinha | Abre, faz ruído e passa | Chega em até 15 s; com um objeto bloqueando o vão, desiste e volta à ronda | M |
| T21 Câmera não muda os sentidos | Mesma semente, duas partidas | Trocar de câmera a cada segundo em uma delas | Partidas iguais | Registros idênticos | M |
| T22 Clima não faz oscilar | Ela em ronda, sem ruído | Alternar seco e chuva forte a cada 2 s, por 60 s | Ronda normal | Mesmo número de trocas de estado da partida sem alternância | M |
| T24 Fora da tela é igual | Mesma semente, duas partidas | Deixá-la fora do quadro em uma delas | Partidas iguais | Registros idênticos | M |
| T25 Cabe no orçamento | Pacote Development, uma criatura, trecho com caça | Medir 60 s | IA dentro da meta | Até 0,5 ms de CPU, meta provisória. GPU continua abaixo de 8 ms | P |
| T26 Todo ataque tem aviso | Ela ao alcance do jogador | Provocar 100 ataques | Aviso antes de cada um | Pelo menos 0,5 s entre aviso e golpe, em todos | M |
| T27 Nunca fica presa | 20 sementes, 6 min de jogo cada, em tempo acelerado | Jogador simulado faz ruídos ao acaso | Ela circula | Nenhum trecho de 10 s sem sair do lugar fora da escuta e do ataque | M |
| T28 O chamado vence a chuva | Chuva forte, janela aberta | Chamar de cada sala vizinha à do jogador, dos cantos mais distantes | O jogador ouve | Margem acima de 0 em todas as combinações. A rua fica de fora: ela não sai do prédio | R, W |
| T29 O jogador ouve pela mesma conta | 10 pares de posições | Tocar um som em cada par | Volume segue o caminho | O custo do áudio é igual ao custo da criatura | W |
| T30 Mesma semente, mesma partida | Jogador simulado com roteiro | Rodar duas vezes | Partidas iguais | Registros idênticos | M |
| T31 Mapa válido | O mapa do protótipo | Conferir salas e aberturas | Nada solto | Toda abertura toca duas salas; toda sala interna tem duas saídas por onde se anda | W |
| T32 Dependências | Código-fonte | Ler os `#include` | Nenhum proibido | `Sound/` não inclui outras pastas do jogo; `Enemy/` só inclui `Sound/` | R |
| T33 Primeiro encontrão | Ela em ronda; jogador parado no caminho | Encostar duas vezes | Na primeira, 1,2 s de folga; na segunda, pega | Nenhum dano durante a folga | M |
| T34 Costume tem piso | Mesmo ruído, no mesmo lugar, 6 vezes, sem resultado | Avaliar a novidade | 1; 0,6; 0,36; 0,3; 0,3; 0,3 | Nunca abaixo de 0,3; volta a 1 em 3 min | R |

**Se T21, T24 e T30 falharem juntos,** o sorteio não está vindo da semente. Resolva T30 primeiro.

## M2: telefone, horários e portas

| ID | Preparação e pré-condições | Ação | Resultado esperado | Critério | Onde |
|---|---|---|---|---|---|
| T13 Nota mudança que pôde perceber | Ela fechou a porta do escritório ao passar | Abrir a porta em silêncio; esperar ela voltar | Investiga as salas vizinhas à porta | Indício do tipo "porta mudou", naquela porta | M |
| T14 Não nota o que não conhecia | Porta que ela nunca tocou | Abrir a porta; ela passa | Nada | Nenhum indício novo | M |
| T16 Rastro expira | Jogador sai da poça | Andar por 30 s | Passo com 7 m de alcance por 20 s, depois 5 m | Volta ao normal entre 20 e 21 s. Pegada visível só existirá com uma criatura que enxerga | W |
| T19 Puzzle continua possível | 20 sementes, 6 min, ela solta | Tentar o puzzle no fim | Resolve | Itens essenciais no lugar e com caminho livre | M |
| T35 Telefone une duas salas | Aparelho fora do gancho na recepção e na rua | Fazer ruído em uma ponta | Ouvido na outra | Sem sinal com os dois no gancho | W |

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
