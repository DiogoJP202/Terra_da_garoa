# Entender a IA

Para o Diogo, e para quem precisar explicar o sistema à banca. Cada decisão aparece com o problema, a saída mais simples, o limite dela e como testar.

> Todo o código citado já está no projeto. A ordem para ler está em [CODE_GUIDE](../CODE_GUIDE.md#9-som).

## As decisões

### 1. O som anda por salas, não em linha reta

- **Problema:** com uma esfera de alcance, a criatura ouve através da parede e o jogador não entende por quê.
- **Por que existe:** o motor sabe a distância entre dois pontos, mas não sabe o que é uma sala.
- **Solução mais simples:** esfera mais um raio. Se o raio bate na parede, corta o som.
- **Quando deixa de bastar:** quando há uma porta aberta ao lado. O raio bate na parede, mas o som passaria.
- **Alternativas:** audição nativa, volumes, acústica física. Comparadas em [SOUND](SOUND.md#salas-e-aberturas).
- **Por que esta:** responde "por qual porta o som chegou", que é o que a criatura precisa para errar de um jeito crível.
- **Como testar:** T02 e T03. Abrir a porta muda a margem em exatamente 6.
- **Erro comum:** esquecer de atualizar a perda quando a porta muda. Por isso a porta avisa, e ninguém pergunta.

### 2. Somar e subtrair metros, sem multiplicar

- **Problema:** chuva precisa esconder passos sem calar um tiro.
- **Por que existe:** um multiplicador corta tudo na mesma proporção.
- **Solução mais simples:** multiplicar por 40% na chuva forte.
- **Quando deixa de bastar:** no primeiro tiro, e dentro de casa.
- **Alternativas:** decibéis, que são corretos e ninguém calcula de cabeça.
- **Por que esta:** você e o Luiz conseguem prever o resultado no papel.
- **Como testar:** confira duas linhas de [SOUND](SOUND.md#contas-prontas) com lápis.
- **Erro comum:** contar a água duas vezes, no ruído e no piso.

### 3. O indício não diz quem fez

- **Problema:** toda IA tem acesso à posição do jogador. É fácil usar sem querer.
- **Por que existe:** no código, tudo está a uma chamada de distância.
- **Solução mais simples:** combinar que ninguém vai usar.
- **Quando deixa de bastar:** no primeiro prazo apertado.
- **Alternativas:** guardar o autor e filtrar depois. Funciona até alguém esquecer o filtro.
- **Por que esta:** o dado não existe do lado da criatura. Não dá para vazar o que não chegou.
- **Como testar:** T07 e T32.
- **Erro comum:** passar o ator "só para depurar" e deixar lá.

### 4. Estados em C++, com nota para escolher

- **Problema:** comportamento espalhado em vários `if` fica impossível de seguir.
- **Por que existe:** cada situação nova parece pedir só mais um caso.
- **Solução mais simples:** um enum e uma função que devolve o próximo estado.
- **Quando deixa de bastar:** acima de uns 8 estados, ou quando dois comportamentos precisam rodar juntos.
- **Alternativas:** Behavior Tree, StateTree, planejadores. Comparadas em [ARCHITECTURE](ARCHITECTURE.md#comparação-dos-modelos).
- **Por que esta:** cabe em um teste de milissegundos e aparece no diff do Git.
- **Como testar:** uma tabela com estado, situação e resultado esperado.
- **Erro comum:** mudar de estado em dois lugares. Só a função decide.

### 5. Trabalhar por evento

- **Problema:** perguntar a cada quadro "ouviu algo?" gasta tempo quase sempre à toa.
- **Por que existe:** `Tick` é o caminho mais curto para começar.
- **Solução mais simples:** `Tick`, com uma criatura e poucas salas.
- **Quando deixa de bastar:** com mais criaturas, ou quando o resultado passa a depender dos quadros por segundo.
- **Alternativas:** timer. É o que a interação já faz, a cada 0,1 s.
- **Por que esta:** o ruído acontece em um instante. É ali que a conta deve rodar.
- **Como testar:** T30. Duas partidas iguais, com quadros por segundo diferentes.
- **Erro comum:** inscrever-se em um evento e não sair ao ser destruído.

### 6. Uma conta para os dois ouvidos

- **Problema:** com câmera fixa, a Unreal mede o volume a partir da câmera. A criatura ao seu lado soaria longe.
- **Por que existe:** em jogos comuns, a câmera e o jogador estão quase no mesmo lugar.
- **Solução mais simples:** mover o ouvinte para o personagem.
- **Quando deixa de bastar:** com paredes. O volume ignoraria a porta fechada.
- **Alternativas:** oclusão por raio, nativa da engine. Tem o mesmo defeito do item 1.
- **Por que esta:** se a criatura ouve pela porta, o jogador também ouve.
- **Como testar:** T29, e fechar os olhos com fone.
- **Erro comum:** ajustar o volume "no ouvido" sem mudar a tabela. As duas coisas se separam em silêncio.

### 7. Memória que enfraquece na leitura

- **Problema:** a criatura precisa esquecer aos poucos.
- **Por que existe:** sem isso, ela volta para sempre ao primeiro ruído.
- **Solução mais simples:** um timer que diminui cada memória.
- **Quando deixa de bastar:** quando se mistura com pausa, câmera lenta ou muitas criaturas.
- **Alternativas:** apagar tudo depois de um tempo fixo. Fica brusco.
- **Por que esta:** guarda só força e hora. A força atual é uma conta na hora de ler.
- **Como testar:** T08. Força 8 vira 4 em 10 s e 2 em 20 s.
- **Erro comum:** guardar o valor já enfraquecido e enfraquecer de novo.

## Erros comuns em IA de inimigo

1. Deixar a criatura mais esperta quando o problema é o jogador não perceber o que ela faz.
2. Consertar uma injustiça com sorteio. Aleatório não é justo, é só imprevisível.
3. Testar só jogando. Você já sabe a resposta, e ela parece óbvia.
4. Ajustar três números de uma vez.
5. Criar uma abstração para a segunda criatura antes de a primeira funcionar.
6. Deixar o painel de depuração para depois.

## Trilha de estudos

Cada tema parte de algo que já existe no projeto.

| Tema | Onde já aparece | Onde vai aparecer | Exercício |
|---|---|---|---|
| Vetores e produto escalar | [TDGTargetRules.h](../../Source/TerraDaGaroa/Targeting/TDGTargetRules.h) | Visão, no futuro | Alvo a 1 m, alcance 2 m, 30° do corpo. A nota é 0,5 × 0,5 + 0,5 × 0,866 = 0,683. Refaça com 60° |
| Distância e ângulo | [TDGAimRules.h](../../Source/TerraDaGaroa/Combat/TDGAimRules.h) | Alcance do ruído | Por que `Score` ignora a altura? O comentário responde |
| Grafos e menor caminho | [TDGSoundPath.h](../../Source/TerraDaGaroa/Sound/TDGSoundPath.h) | Rota da criatura, que a Unreal calcula | Ache no papel o caminho do som de (12, 6) no escritório até (2, 4) na recepção. Resposta abaixo |
| Probabilidade e semente | [TDGEnemyController.cpp](../../Source/TerraDaGaroa/Enemy/TDGEnemyController.cpp), `PickPoint`, e T27 completo, com 20 sementes | Teste com cinco pessoas | Por que 5 pessoas mostram um problema, mas não provam uma preferência? |
| Máquina de estados | [TDGEnemyRules.h](../../Source/TerraDaGaroa/Enemy/TDGEnemyRules.h) | Segunda criatura | Desenhe os cinco estados no papel, só lendo a função. Compare com o diagrama de [ARCHITECTURE](ARCHITECTURE.md#decisão) |
| Nota (utility) | `TDGTargetRules::Score` e [TDGEvidence.h](../../Source/TerraDaGaroa/Enemy/TDGEvidence.h), `Note` | Ritmo, se entrar | Um ruído de força 6 a 10 m e outro de força 4 a 2 m: qual ela segue? Resposta abaixo |
| Eventos | [TDGCombatComponent.h](../../Source/TerraDaGaroa/Combat/TDGCombatComponent.h#L98) e [TDGPhoneCallComponent.h](../../Source/TerraDaGaroa/Prototype/TDGPhoneCallComponent.h) | – | Quem ouve `OnNoise`? E por que a criatura não pode? |
| C++ na Unreal e memória | [TDGSoundSubsystem.h](../../Source/TerraDaGaroa/Sound/TDGSoundSubsystem.h), lista de ouvintes | – | Por que ela guarda uma referência fraca de cada ouvinte? |
| Dados fora do código | [TDGLocomotionConfig.h](../../Source/TerraDaGaroa/Character/TDGLocomotionConfig.h) | Horário do trem | Abra `DA_Creature` e `DA_Noise`. Que valores o Luiz pode mudar sem você? |
| Medir | `-TDGBench`, com o custo dela por quadro | Cenário definitivo e animação | Quanto varia entre três rodadas iguais? |
| Depurar comportamento | Painel (`P`) e registro em CSV | – | Depois de ser pego, explique o motivo só pelo painel |

**Resposta do exercício de grafos.** Com tudo fechado, há dois caminhos:
- pelo corredor: 12,7 m, mais 6 da porta do escritório, dá **18,7**;
- pela área de serviço: 12,2 m, mais duas portas de 6, dá 24,2.

O som chega pelo corredor. Se as duas portas de serviço estiverem abertas, esse caminho cai para 12,2 e vence. A criatura passa a achar que o barulho veio **da área de serviço**. É assim que uma porta aberta engana.

**Resposta do exercício de nota.** O primeiro vale 6/8 ÷ (1 + 10/10) = 0,375. O segundo, 4/8 ÷ (1 + 2/10) = 0,417. Ela prefere o segundo. Mas, se já estiver a caminho do primeiro, não troca: 0,417 não passa de 0,375 × 1,3 = 0,488.

## Regras que valem reescrever à mão

São funções puras e pequenas, já escritas e testadas. Em uma branch sua, apague o corpo de uma delas, escreva de novo sem olhar e rode o teste até passar. É o jeito mais rápido de conseguir explicá-la à banca.

| Função | O que ensina | Teste |
|---|---|---|
| `Margin`, em [TDGSoundRules.h](../../Source/TerraDaGaroa/Sound/TDGSoundRules.h) | Traduzir a regra do papel para o código | `Sound.MarginRule` |
| `StrengthAt`, em [TDGEvidence.h](../../Source/TerraDaGaroa/Enemy/TDGEvidence.h) | Tempo e exponencial | `Enemy.MemoryFades` |
| `NextState`, em [TDGEnemyRules.h](../../Source/TerraDaGaroa/Enemy/TDGEnemyRules.h) | Máquina de estados | `Enemy.StateRules` |
| `Find`, em [TDGSoundPath.h](../../Source/TerraDaGaroa/Sound/TDGSoundPath.h) | Dijkstra | `Sound.CheapestPath` |

Rode um teste só com `.\Scripts\Invoke-Tests.ps1 -Filter TerraDaGaroa.Sound.MarginRule`.

## Leituras

- [Introdução a grafos e A*](https://www.redblobgames.com/pathfinding/a-star/introduction.html), Red Blob Games. Interativo, em inglês. Leia antes de abrir `TDGSoundPath.h`.
- [State](https://gameprogrammingpatterns.com/state.html) e [Observer](https://gameprogrammingpatterns.com/observer.html), Game Programming Patterns. Em inglês.
- [Visual Logger](https://dev.epicgames.com/documentation/en-us/unreal-engine/visual-logger-in-unreal-engine) e [Unreal Insights](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-insights-in-unreal-engine), documentação da Epic.
- O capítulo de [Splinter Cell: Blacklist](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter28_Modeling_Perception_and_Awareness_in_Tom_Clancy's_Splinter_Cell_Blacklist.pdf). É a leitura mais próxima do que vamos fazer.

## Perguntas que a banca pode fazer

1. Por que não usaram a audição da Unreal?
2. Como garantem que a criatura não trapaceia?
3. Por que não usaram aprendizado de máquina?
4. O que acontece com dez criaturas?
5. Como sabem que o jogador percebeu?

As respostas estão em [SOUND](SOUND.md), [ARCHITECTURE](ARCHITECTURE.md) e [PROTOTYPE](PROTOTYPE.md). Se alguma não ficar clara com as suas palavras, o documento precisa melhorar.
