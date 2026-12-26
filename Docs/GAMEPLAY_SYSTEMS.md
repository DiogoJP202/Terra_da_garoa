# Sistemas de gameplay

Atualize a coluna de estado no mesmo commit que mudar o sistema. Os sistemas das fases 1, 2b, 2c e 2d são protótipo: passam nos testes, mas ainda não foram avaliados por jogadores de fora. Os da [fundação](#fundação) são definitivos no código e provisórios no conteúdo, e ninguém os jogou ainda. O estilo visual não é gameplay e está em [TECHNICAL_ARCHITECTURE](TECHNICAL_ARCHITECTURE.md#estilo-visual).

Estados: `Implementado e validado`, `Implementado e não validado`, `Planejado`, `Bloqueado`, `Aguardando decisão`, `Descartado`.

| Sistema | Estado | Fase | Depende de |
|---|---|---|---|
| Movimentação | Implementado, aguardando playtest | 1 | n/a |
| Câmera por zonas | Implementado, aguardando playtest | 1 | Movimentação |
| Câmera de terceira pessoa | Descartado e removido ([D-010](DECISIONS.md)) | 1 | Movimentação |
| Interação de teste | Implementado, aguardando playtest | 1 | Movimentação |
| Interação unificada | Implementado, aguardando playtest | 2 | Movimentação |
| Mira e ataque de teste | Implementado, aguardando playtest | 2b | Câmera |
| Som por salas e portas | Implementado, aguardando playtest | 2c | Movimentação |
| Criatura que caça pelo som | Implementado, aguardando playtest | 2c | Som |
| Chuva e trovão cobrindo ruídos | Implementado, aguardando playtest | 2c | Som |
| Telefone de disco e ramais | Implementado e aceito pelo desenvolvedor, aguardando playtest | 2d | Som, criatura |
| Corpo animado do jogador | Implementado e aceito pelo desenvolvedor, aguardando playtest | Antes do [M3](AI/MILESTONES.md#m3-ouvinte-definitivo) | Movimentação, som, mira |
| Inventário, documentos e inspeção | Implementado, aguardando playtest | 4 | Interação |
| Vida, curativo e captura | Implementado, aguardando playtest | 4 | Criatura, inventário |
| Persistência (save) | Implementado, aguardando playtest | 4 | IDs estáveis nos objetos |
| Puzzles, gavetas e portas trancadas | Implementado, aguardando playtest | 2 e 4 | Interação, inventário, save |
| Recarga e munição | Aguardando decisão | 5 | Combate |
| Combate | Aguardando decisão | 5 | Esquema de controle, A ou B |
| Inimigo comum | Planejado | 6 | Combate |
| Investigação e escritório mental | Aguardando decisão | 7 | Design do escritório, mecânica central |
| Sanidade e ramificação | Aguardando decisão | 8 | Aprovação da equipe |
| Inimigo perseguidor | Aguardando decisão | n/a | Ideia não aprovada |

## Fase 1: movimentação, câmera e interação de teste

**Mapa:** `Content/TDG/Prototypes/Camera/L_Prototype_Camera`, com sala, corredor em L, segunda sala, obstáculos, duas portas, um objeto interativo e pelo menos cinco zonas de câmera, uma delas com inversão proposital de 180°.

**Personagem:** um boneco animado provisório, descrito [mais abaixo](#corpo-animado-do-jogador). Velocidade e rotação vêm de um Data Asset.

**Regras de câmera**

- A zona atual permanece ativa até o jogador sair dela, salvo entrada em zona de prioridade maior.
- Zonas vizinhas se sobrepõem na passagem.
- Portas não ficam na fronteira entre duas zonas.
- A caixa de saída de uma zona é maior que a de entrada, para a câmera não alternar em cima da linha.
- A porta fecha sozinha quando o jogador se afasta. Fechá-la à mão poderia esconder o personagem atrás dela.

**Regras de movimento**

- Tanque: esquerda e direita giram; frente e trás seguem a frente do personagem.
- Relativo à câmera: o direcional segue o enquadramento. Após um corte, a referência antiga vale até o direcional ser solto ou mudar bastante de direção.

**Regras de interação**

- Detectar objetos próximos, selecionar um só por distância e direção, dar feedback visual, interagir e mudar o estado do objeto.
- O objeto não sabe qual câmera está ativa.

**Critérios de aceite**

- [ ] A e B percorrem o mesmo trajeto, com troca por tecla e sem reiniciar o mapa.
- [ ] Parado na fronteira entre zonas, a câmera não alterna.
- [ ] Segurando o direcional durante um corte, o personagem não inverte a direção.
- [ ] A mesma porta funciona nas duas opções sem código específico de câmera.
- [ ] Testes automatizados cobrem a escolha de zona e a conversão de direção.
- [ ] Observações de playtest registradas em [DECISIONS.md](DECISIONS.md).

## Fase 2b: mira e ataque de teste

**Mapa:** o mesmo da Fase 1, com quatro alvos parados, de vida 2, e um que avança, de vida 4. Um tiro no corpo tira 1 e na cabeça, 2.

**Regras de mira**

- Segurar a mira ergue a arma e prende os pés, nas duas opções. O disparo só sai com a arma no alto.
- As teclas viram o corpo, devagar: em A, `A` e `D` pelo corpo; em B, `WASD` pela tela.
- O mouse desvia a mira em volta da frente do corpo, até 15° para os lados e 20° na altura. Além disso é preciso virar o corpo.
- A altura só vale com o cursor sobre um alvo. Fora dele o tiro sai reto.
- Um laser vermelho vai da arma até onde o tiro bateria. O cursor existe, mas não aparece na tela.
- Um alvo que a câmera não mostra pode ser atingido virando o corpo para ele.

**Trava automática (tecla `T`, só para comparação)**

- A arma trava no alvo mais próximo à frente do corpo. Alvo atrás do corpo, atrás de parede ou já caído não conta.
- `A` e `D` passam para outro alvo daquele lado: o lado do corpo na opção A, o lado da tela na opção B. Sem alvo, o direcional vira o corpo.
- Mira no centro do corpo, então nunca acerta a cabeça.
- Se o alvo travado estiver fora do quadro, uma seta na borda aponta para ele.

**Regras de ataque**

- O golpe sai do corpo. Parede e porta fechada bloqueiam, mesmo que a câmera enxergue o alvo.
- Sem mirar, o ataque é uma facada para a frente do corpo, que sai ao soltar o botão. Um toque é rápido e tira 1. Segurar 0,5 s é forte: tira 2, demora mais para se recuperar e empurra o alvo que avança.
- Erguer a arma desiste da carga. A recuperação de um golpe não carrega o próximo.
- Dano, alcance, raio, tempos, carga e empurrão ficam em `DA_Pistol`, `DA_Knife` e `DA_KnifeHeavy`.

**Regras do alvo que avança**

- Espera o jogador entrar na Sala 2, anda em linha reta, para em obstáculos e recua ao encostar. Não causa dano e não desvia: percepção e navegação são da Fase 6.

**Critérios de aceite**

- [ ] O mesmo alvo recebe o mesmo dano em A e B, sem código de combate por câmera.
- [ ] O mouse leva a mira para o lado certo da tela, inclusive com a câmera de frente para o personagem, e não passa do limite.
- [ ] Um tiro na cabeça derruba um alvo parado; no corpo são dois.
- [ ] Na trava, a troca de alvo vai para o lado pedido.
- [ ] Os cinco alvos podem ser derrubados nas duas opções, com as duas miras.
- [ ] Observações de playtest registradas em [DECISIONS.md](DECISIONS.md).

## Fase 2c: a criatura que só ouve

**Mapa:** `Content/TDG/Prototypes/Creature/L_Prototype_Creature`, com rua, recepção, corredor, escritório e área de serviço em caixas cinza. Planta em [AI/PROTOTYPE](AI/PROTOTYPE.md#versão-mínima-m1).

**Objetivo:** pegar o documento no escritório e voltar à rua. Não há arma. Ser pego recomeça a partida.

**Ruído de cada ação.** O alcance é até onde se ouve sem nada no caminho.

| Ação | Alcance |
|---|---|
| Respirar, parado | 1 m |
| Passo leve (`Ctrl`) | 2 m |
| Andar | 5 m |
| Correr | 12 m |
| Porta ou janela, no passo leve | 4 m |
| Porta ou janela, andando | 6 m |
| Porta ou janela, correndo: bate | 18 m |
| Porta da rua, fechando sozinha | 4 m |
| TV | 10 m |

**Regras do som**

- O som anda pelas portas, janelas e vãos, nunca pela parede. Porta fechada tira 6 m, e janela fechada, 8 m.
- A porta da rua tem mola: fica aberta 3 s e se fecha sozinha, devagar ([D-024](DECISIONS.md#d-024-a-porta-da-rua-se-fecha-sozinha)). Com alguém no vão, ela espera. As outras portas e a janela ficam como foram deixadas.
- A TV ligada encobre os ruídos perto dela e atrai a criatura uma vez a cada vez que é ligada.
- O jogador ouve a criatura pela mesma conta. Conta completa em [AI/SOUND](AI/SOUND.md).

**Regras do clima**

- A partida é toda no seco ou toda na chuva forte. `C` troca e recomeça.
- A chuva encobre 9 m de qualquer ruído na rua. Dentro, com tudo fechado, não encobre quase nada; com a janela do corredor aberta, até 7 m. A porta da rua também deixa a chuva entrar, mas só nos segundos em que está aberta.
- O trovão dura 2 s e encobre muito mais, até com tudo fechado. Um relâmpago avisa 2 s antes, em qualquer cômodo.
- A chuva esconde a criatura do jogador na mesma medida. O chamado dela vence a chuva, e o grito e o aviso do golpe vencem até o trovão.
- Ela não vai conferir a chuva nem o trovão.

**Regras da criatura**

- É cega. Só sabe o que ouve, e sempre com erro: o lugar aproximado, ou a porta por onde o som chegou.
- Sobra pouco do ruído (até 3 m): ela para e escuta. De 3 a 8 m, vai conferir. Acima de 8 m, corre.
- Parada escutando, ouve 1,5 vez mais longe. Correndo, ouve menos.
- Abre as portas do caminho e as deixa abertas. Não sai do prédio nem passa pela janela.
- Procura em 3 pontos e desiste.
- O primeiro encontrão da partida dá 1,2 s para fugir. Do segundo em diante, ela avisa e agarra 0,6 s depois quem ainda estiver ao alcance.
- Corre mais que o jogador ([D-023](DECISIONS.md#d-023-correr-não-escapa-da-criatura)). O que salva é o silêncio, uma porta fechada entre os dois ou a rua.
- Todos os números ficam em `DA_Noise` e `DA_Creature`.

**Critérios de aceite**

- [ ] O jogador sabe onde ela está só pelo som, com fone.
- [ ] Fechar uma porta ajuda de um jeito que o jogador percebe.
- [ ] O primeiro encontrão parece justo.
- [ ] Quem é pego consegue dizer por quê.
- [ ] O jogador percebe sozinho que a chuva muda o jogo.
- [ ] O [teste com cinco pessoas](AI/PROTOTYPE.md#teste-com-jogadores) atinge os mínimos.

## Fase 2d: o telefone

**Mapa:** `Content/TDG/Prototypes/Phone/L_Prototype_Phone`. É o prédio da Fase 2c com um orelhão na rua, um telefone na recepção, outro na área de serviço e um bilhete no balcão da recepção.

**Objetivo:** o mesmo da Fase 2c. Dá para vencer sem ligar.

**Regras do orelhão**

- `E` pega o fone, e a câmera corta para perto do disco.
- `0` a `9`, em cima ou no teclado numérico, discam. Dá para digitar rápido: os números esperam a vez.
- A mão leva o dedo ao furo, gira o disco até o batente e solta. O disco volta a 10 estalos por segundo, e o zero vale dez estalos. Um ramal leva de 2 a 8 s.
- O quarto número completa a ligação. Ramal que não existe ou fora do gancho dá ocupado.
- `E` ou `WASD` largam o fone. No meio de uma ligação ele fica pendurado, e a ligação continua. `E` volta a ela. Discar de novo desliga e começa outra.
- Só quem está com o fone ouve a linha, e a chuva da rua não a encobre.

**Regras dos telefones do prédio**

- Tocam até 5 vezes, uma a cada 5 s. Se ninguém vem, a ligação cai.
- Quando a criatura chega a 1,30 m, derruba o fone. O toque para e a linha abre: a rua e aquele cômodo passam a se ouvir, com perda de 2 m.
- Com o fone caído, o ramal dá ocupado. `E` no aparelho o põe de volta no gancho.
- Ela se acostuma com o toque, como com a TV. Não sabe o que é um telefone: só vai conferir um barulho.

| Ruído | Alcance |
|---|---|
| Telefone tocando | 30 m |
| Fone caindo | 10 m |
| Estalo do disco | 6 m |
| Tom de linha, de chamada ou de ocupado | 5 m |
| Disco girando | 4 m |
| Pegar ou largar o fone | 3 m |

**Critérios de aceite**

- [ ] Discar continua bom na terceira ligação.
- [ ] Dá para saber, só pelo fone, que ela atendeu.
- [ ] Fica claro qual ramal ajuda.
- [ ] Depois de ligar, entrar ainda dá medo.

## Corpo animado do jogador

**Mapas:** os quatro do protótipo. O boneco entrou no lugar da cápsula, que continua lá, invisível: é ela que anda, colide e atira.

**Objetivo:** achar os problemas do primeiro personagem animado do projeto antes que o Thiago modele o definitivo.

| Situação | O que o corpo faz |
|---|---|
| Parado | Respira |
| Passo leve, nos dois mapas do prédio | Anda agachado |
| Andando e correndo | Muda o tamanho do passo com a velocidade |
| De costas, no controle A | A caminhada ao contrário |
| Virando parado | Troca os pés, sem ruído |
| Mirando, no protótipo e na rua | Ergue a arma com as duas mãos, e o tronco acompanha o laser |

**Regras**

- O passo avança com a distância andada, e o ruído sai quando o pé encosta no chão ([D-027](DECISIONS.md#d-027-o-passo-manda-na-animação-e-no-ruído)).
- Entre duas velocidades, o passo tem tamanho intermediário. De costas são 58 cm, e não 75, porque o personagem anda mais devagar.
- Girar no lugar não faz ruído, mas também não apaga o de quem anda aos pedacinhos.
- `B` troca entre o corpo que dobra e o corpo em partes rígidas, só para a equipe comparar.
- Velocidade, giro, mira, colisão e alcance dos ruídos são os de antes.

**Limites conhecidos:** os pés giram junto com o corpo e escorregam um pouco ao frear ou raspar na parede. Facada, ferimento e morte não têm animação.

**Estado:** aceito como está em 25/12/2026, depois de o desenvolvedor jogar nos quatro mapas. A lista abaixo não foi respondida item por item. A escolha do corpo é da equipe, e até lá fica o que dobra.

**Critérios de aceite**

- [ ] Os pés parecem firmes.
- [ ] A equipe escolheu entre o corpo que dobra e o em partes.
- [ ] O passo leve agachado passa a ideia de silêncio.
- [ ] O controle continua igual ao da cápsula.
- [ ] Dá para achar o personagem no escuro.

## Fundação

**Mapa:** `Content/TDG/Prototypes/Foundation/L_Prototype_Foundation`, com rua, recepção, escritório, corredor, copa, depósito e arquivo.

**Objetivo:** buscar a pasta do apartamento 32 no arquivo trancado e voltar para a rua. Os textos são de teste, não a história do jogo.

| Tecla | O que faz |
|---|---|
| `WASD`, `Shift`, `Ctrl` | Andar, correr, passo leve |
| `E` | Pegar, ler, abrir, usar |
| `Tab` ou `I` | Pertences e documentos. Pausa o jogo |
| `P` ou `Esc` | Pausa |
| `0` a `9` | Discar no orelhão ou escrever o número no cadeado |

O movimento é o relativo à câmera (B). A troca entre A e B, com `1` e `2`, continua só nos mapas de protótipo.

**Inventário**

- São 8 espaços. Papéis e anotações não ocupam nenhum.
- Só aparecem os comandos que o item aceita: usar, equipar, examinar, combinar, mover, organizar e descartar.
- Sem espaço, o item fica onde está. Combinar só acontece se o resultado couber.
- Item essencial não pode ser descartado. Descartar destrói, depois de confirmar.
- Os itens essenciais de um mapa precisam caber juntos nos 8 espaços. Assim, um inventário cheio sempre tem algo que pode sair, e ninguém fica preso. Um teste confere cada mapa. Quando o jogador puder levar itens de um mapa a outro, a conta terá de somar os dois.
- Equipar a lanterna a acende. É o único item de equipar.

**Documentos e inspeção**

- Ler um papel do mapa o guarda nos documentos. O que está preso à parede ou à mesa também entra na coleção, mas continua no lugar.
- Na inspeção, `WASD` ou arrastar o mouse gira o objeto, `Q`, `E` ou a roda aproximam e `R` endireita. Uma pista só pode ser anotada depois de virar o objeto para ela e chegar perto.

**Vida e captura**

| Condição | Vida, de 100 |
|---|---|
| Estável | mais de 75 |
| Ferido | até 75 |
| Grave | até 50 |
| Crítico | até 25 |

- Ser pego custa 40. Ela segura por 1,2 s, solta e fica parada por 3 s.
- A gaze devolve 45. Sem ferimento, ela não é gasta.
- Sem vida, o jogador volta ao último registro e perde o que veio depois dele.
- Os números estão em `DA_Capture` e na ficha da gaze.

**Registro**

- Bater o ponto na copa registra o progresso. Não dá para registrar com a criatura atrás do jogador.
- O que fica guardado e o que recomeça está em [P0_STATUS](P0_STATUS.md#o-que-o-save-guarda).

**Trancas e puzzles**

- `E` destranca com a chave certa, se o jogador a tiver, e o segundo `E` abre. A chave errada só pode ser testada pelo inventário.
- Porta trancada também segura a criatura. O som passa como em qualquer porta fechada.
- Ao abrir, o som e a passagem ficam livres assim que a folha começa a girar. Ao fechar, os dois só mudam quando ela encosta no batente.
- Quem já sabe o número do cadeado pode usá-lo sem ter achado a foto.

**Critérios de aceite**

- [ ] Dá para concluir sem que ninguém explique as teclas.
- [ ] As letras das telas são legíveis na distância normal do monitor.
- [ ] O caminho da foto até a chave é entendido sem ajuda.
- [ ] Ser pego assusta sem parecer injusto.
- [ ] Ninguém perde progresso sem entender por quê.

### Montar uma fase com estas peças

Nada aqui pede código. As peças estão em `Content/TDG/Prototypes/Foundation/`. Um exemplo de cada uma está no mapa.

| Para ter | Faça |
|---|---|
| Um item novo | Crie um Data Asset do tipo `TDGItemDefinition` em qualquer pasta de `Content/TDG`, com um `Id` que nunca mais muda. Ponha um `BP_WorldItem` no mapa e escolha a ficha em `Item` |
| Um papel | Ficha do tipo `TDGDocumentDefinition` e um `BP_WorldPaper`. Marque `Stays In Place` se ele não sai de onde está |
| Dois itens que viram um | Data Asset do tipo `TDGItemRecipe` |
| Uma pista escondida em um objeto | Na ficha dele, em `Points`: o lado, o quanto aproximar, a frase e a anotação que ele revela |
| Uma porta com chave | `BP_FoundationDoor`. No componente `Lock`, ponha `State` em `Trancada` e escolha `Key` |
| Um trinco de um lado só | O mesmo, com `State` em `Trinco de um lado`. `Bolt In Front` diz de que lado ele está |
| Uma gaveta | `BP_FilingCabinet`. Ponha os itens no lugar com ela fechada e liste-os em `Contents` |
| Um cadeado de números | `BP_PadlockCabinet`. No componente de puzzle, `Puzzle Id` e `Answer` |
| Um puzzle que solta outra coisa | Em `Releases`, aponte a porta ou a gaveta. Em `Conditions`, o que precisa ter acontecido antes |
| Um ponto de registro | `BP_PunchClock`, com um `Checkpoint Id` que não se repete no jogo. A seta marca onde o jogador volta |
| Um objetivo com final | `TDGGoal`: o documento a buscar, os dois textos de objetivo e o final |
| Captura que fere e solta | Um `TDGEncounter` no mapa, com `DA_Capture` |

**Antes de salvar um mapa:** com uma porta trancada, o `RecastNavMesh` dele precisa de `Runtime Generation` em `Dynamic Modifiers Only`. Os testes `TerraDaGaroa.Art` reprovam o mapa que esquecer isso, repetir um ID ou passar do limite de luzes com sombra.

## Fases seguintes

Critérios de aceite vindos do quadro da equipe. As regras serão detalhadas no início de cada fase.

| Sistema | Aceite |
|---|---|
| Combate | Um encontro com arma à distância e corpo a corpo, sem lógica duplicada por câmera |
| Inimigo comum | Percebe, aproxima, ataca, recupera e reage, com perigo legível |
| Escritório mental | Entrada, saída e uma investigação pequena completa |
| Sanidade | Uma consequência reproduzível e com feedback |
