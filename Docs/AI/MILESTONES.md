# Etapas da IA

> **Só o M1 e o telefone do M2 estão aprovados.** O código do M1 está pronto e espera o teste com cinco jogadores, que decide o resto do M2. O telefone não esperou por ele: está pronto e fica no jogo ([D-025](../DECISIONS.md#d-025-o-telefone-antes-do-teste-do-m1)). As outras etapas são propostas. A ordem do jogo inteiro fica em [ROADMAP](../ROADMAP.md).

## Prazo e premissas

- **Entrega em até 3 meses,** contados de 24/12/2026. A data exata ainda não existe.
- **Um programador.** Nenhuma etapa supõe trabalho de código em paralelo.
- **As horas são da implementação feita comigo.** Base: a Fase 1 levou 2,1 h entre o primeiro e o último commit, e as fases 2b e 3, somadas, 4,3 h. O telefone, estimado em 1,5 a 3 h, levou 2,2 h pela mesma conta.
- **Fora das horas:** sua leitura do código, partidas de teste, arte, som, design e as fases 2 e 4. É isso que vai ocupar os 3 meses.
- Não há base para estimar o trabalho do Thiago, do Felipe e do Luiz. Os cartões em [TEAM](TEAM.md) pedem a estimativa a eles.

**Diagrama: roadmap**

```mermaid
flowchart TD
  subgraph T1["Primeiro terço"]
    M1["M1: Ouvinte em caixas cinza"] --> P{"Portão: 5 jogadores"}
    P -- falhou --> AJ["Ajustar, até 2 vezes"]
    AJ --> P
    M1 --> M2a["M2, primeira parte: telefone"]
    P -- passou --> M2["M2, segunda parte: horários e rastros"]
    M2a --> M2
  end
  subgraph T2["Segundo terço"]
    M3["M3: Ouvinte definitivo"] --> X["Um extra, se couber: M4, M5 ou M6"]
  end
  subgraph T3["Último terço: nenhum sistema novo"]
    M7["M7: fechamento"]
  end
  M2 --> M3
  M3 --> M7
  X --> M7
```

| Etapa | Prioridade | Horas comigo | Confiança |
|---|---|---|---|
| M1 Ouvinte em caixas cinza | P0 | 2 a 4 | Média |
| M2, primeira parte: telefone de disco | P1 | 1,5 a 3 | Média |
| M2, segunda parte: horários e rastros | P1 | 1 a 2 | Média |
| M3 Ouvinte definitivo | P0 | 2 a 3 | Baixa: depende de arte e som que ainda não existem |
| M4 Reconstituição (extra) | P1 | 1 a 3 | Baixa: depende do desenho do escritório mental |
| M5 Vizinha de Cima (extra) | P2 | cerca de 1 | Média |
| M6 Ritmo (extra) | P2 | cerca de 1 | Média |
| M7 Fechamento | P0 | 2 a 4 | Baixa: depende do que os testes acharem |

## Três cenários

| Cenário | Inclui | Resultado |
|---|---|---|
| **Mínimo** | M1 e o teste com jogadores | Prova ou derruba a ideia. Já rende um capítulo do TCC |
| **TCC, recomendado** | M1, M2, M3 e M7, com as fases 2 e 4 reduzidas | Um prédio, uma criatura, de 10 a 15 minutos de jogo |
| **Comercial, no futuro** | Zelador com visão, outras criaturas, comunicação, diretor, save completo, sanidade | Vários lugares e criaturas que se cruzam |

**Ordem de corte,** se o prazo apertar: M6, M5, M4, depois os itens do M2 um a um, começando pelo trem. M1, M3 e M7 não saem.

## M1: Ouvinte em caixas cinza

| | |
|---|---|
| **Objetivo** | Descobrir se o jogador entende e usa a regra do som |
| **Resultado jogável** | Pegar o documento e sair, no seco e na chuva forte |
| **Pré-requisitos** | Plano próprio, aprovado em 24/12/2026; editor fechado para compilar |
| **Depende de** | Nada bloqueado |
| **Arquivos** | `Sound/`, `Enemy/`, `Weather/`, mapa e porta de teste em `Prototype/`, testes em `Tests/` |
| **Classes** | As 15 peças de [ARCHITECTURE](ARCHITECTURE.md#peças-do-m1) |
| **Complexidade** | Alta: é a primeira vez com navegação, IA e áudio neste projeto |
| **Aceite** | T02 a T09, T17, T21, T22, T24 a T34, T37 a T39, os 43 testes de antes e o [teste com jogadores](PROTOTYPE.md#teste-com-jogadores) |
| **Alternativa mais simples** | Sem áudio próprio no fone, só com o painel. Rejeitada: o jogador é quem precisa ouvir |
| **O que dá para cortar** | TV, depois trovão. Porta, janela e chuva ficam |

**Diagrama: ordem de implementação**

```mermaid
flowchart TD
  subgraph E1["Entrega 1: partida no seco"]
    A["1. Regras puras e testes"] --> B["2. Salas, aberturas e sistema de som"]
    B --> C["3. Mapa em caixas cinza"]
    C --> D["4. Passos e passo leve"]
    D --> E["5. Criatura e navegação"]
    E --> F["6. Partida, painel e sementes"]
    F --> G["7. Áudio no fone"]
    G --> H["8. Build para jogar"]
  end
  subgraph E2["Entrega 2: chuva e teste com jogadores"]
    I["9. Chuva e trovão"] --> J["10. Registro em CSV e partidas longas"]
    J --> K["11. Medição e build do teste"]
  end
  H --> I
```

| # | Tarefa | Tamanho | Pronto quando |
|---|---|---|---|
| 1 | Contas de som, memória e decisão, sem mapa | P | Pronta: T02 a T05, T08 e T34 como regra |
| 2 | Salas, aberturas e subsistema | M | Pronta: T02 e T03 com atores |
| 3 | Mapa, portas, janela, TV e navegação | M | Pronta: T31 |
| 4 | Passos por distância e passo leve | P | Pronta: o ruído bate com a tabela |
| 5 | Corpo, rotas, portas e estados | G | Pronta: T06, T07, T09, T17, T26, T33 e T27 curto |
| 6 | Ganhar, perder, recomeçar, painel e semente | M | Pronta: T30 |
| 7 | Dez sons provisórios e volume pelo caminho | M | Pronta: T29 |
| 8 | Build para jogar e ajustar | P | Pronta |
| 9 | Chuva forte, relâmpago e trovão, com os sons deles | P | Pronta: T04, T05, T22, T28 e T37 com o clima |
| 10 | Registro em CSV e partidas longas | M | Pronta: T21, T24, T38, T39 e T27 completo |
| 11 | Medição e build do teste com jogadores | P | Pronta: T25. Falta o teste com pessoas |

**Riscos**

| Risco | Resposta |
|---|---|
| Ela trava em porta | T27 roda horas de jogo antes de alguém jogar |
| O jogador não entende | Dois ajustes; depois, a versão simples |
| Som provisório ruim atrapalha o teste | Você ouve no fone antes de chamar alguém |

**Para avançar:** testes passando e os critérios com jogadores atingidos.

## Portão: cinco jogadores

Sem código. Roteiro em [PROTOTYPE](PROTOTYPE.md#teste-com-jogadores). A equipe sai dele com três respostas: seguir ou não, o que ajustar e se o barulho da cidade é a mecânica central (D-011).

## M2: telefone e horários

| | |
|---|---|
| **Objetivo** | Dar ao jogador ferramentas que vêm da investigação |
| **Resultado jogável** | Primeira parte: descobrir um ramal, ligar do orelhão e passar enquanto ela atende. Segunda: escolher a hora e o caminho |
| **Pré-requisitos** | Primeira parte: nenhum. Foi feita em 25/12/2026, antes do portão ([D-025](../DECISIONS.md#d-025-o-telefone-antes-do-teste-do-m1)). Segunda: M1 aprovado no portão |
| **Depende de** | Nada para o protótipo. As versões definitivas de porta, documento e telefone vêm com a Fase 2 reduzida e o puzzle do Luiz |
| **Arquivos** | `Sound/` (abertura com duas pontas, pisos), `Camera/` (corte para o disco), `Prototype/` (aparelhos, orelhão e bilhete), `Weather/` (transições), `Enemy/` (memória de portas) |
| **Tarefas** | Primeira parte: telefone de disco que toca, é atendido e fica fora do gancho; bilhete com os ramais. Segunda: trem com horário; chuva que diminui; poça e sapato molhado; carpete e vidro; memória de portas |
| **Complexidade** | Média: quase tudo usa peças do M1 |
| **Aceite** | Primeira parte: T19 e T35, que passam. Segunda: T13, T14 e T16. No fim, uma pessoa de fora resolve o puzzle sem ajuda |
| **Riscos** | Muita regra nova de uma vez. Entram uma por vez, com teste |
| **Alternativa mais simples** | Só o telefone e a chuva que acaba |
| **O que dá para cortar** | Trem, vidro, carpete, memória de portas, nessa ordem |
| **Para avançar** | O puzzle funciona em 20 partidas simuladas sem travar |

Valores iniciais do trem: fundo de 20 m na rua por 8 s, a cada 90 s.

## M3: Ouvinte definitivo

| | |
|---|---|
| **Objetivo** | Trocar o provisório por arte, som e cenário reais |
| **Resultado jogável** | A primeira fase do jogo, com a criatura pronta |
| **Pré-requisitos** | Personagem de teste já animado na Unreal (feito, com um boneco provisório), planta aprovada, sons do Felipe |
| **Depende de** | Thiago, Felipe e Luiz |
| **Arquivos** | Malha e animações, Blueprint da criatura, sons, legendas, mapa definitivo |
| **Tarefas** | Trocar o corpo; ligar seis animações; sons finais; legendas de som; tiro que atordoa e faz barulho; marcar salas e aberturas no mapa real |
| **Complexidade** | Alta: três áreas chegam juntas |
| **Aceite** | Todos os testes do M1 e M2 no mapa real, T36, meta de GPU mantida |
| **Riscos** | É o elo mais fraco do plano. Por isso o teste de cada parte começa no primeiro terço |
| **Alternativa mais simples** | Corpo em partes rígidas, sem deformação |
| **O que dá para cortar** | Animação de abrir porta (vira pausa e som); variações de passo |
| **Para avançar** | Dez minutos jogáveis do início ao fim |

## Extras: um de cada vez

| | M4 Reconstituição | M5 Vizinha de Cima | M6 Ritmo |
|---|---|---|---|
| **Objetivo** | Ligar criatura e investigação | Segunda ameaça barata | Ajustar pressão e alívio |
| **Resultado jogável** | O escritório mostra o que ela ouviu | Um andar que reage ao seu barulho | Rondas menos previsíveis |
| **Pré-requisito** | Aval do Luiz | M2 pronto | O teste mostrar tédio ou cansaço |
| **Tarefas** | Ler o registro, pôr alfinetes na planta, uma cena | Ouvinte fixo no teto, três níveis, batida de 18 m | Quatro estados e pesos por sala |
| **Complexidade** | Média | Baixa | Baixa |
| **Aceite** | Quem perdeu explica o motivo depois de ver | T11 e T12 | T20 |
| **Risco** | Virar enciclopédia | Irritar por repetição | Resolver um problema que não existe |
| **Mais simples** | Uma lista de fatos, sem planta | Um nível só | Só o descanso depois da caça |

## M7: fechamento

| | |
|---|---|
| **Objetivo** | Versão de entrega |
| **Resultado jogável** | Pacote Shipping, do menu ao fim |
| **Depende de** | M3 |
| **Tarefas** | Medir e corrigir desempenho; segunda rodada de teste com pessoas; ajustar valores; gerar o pacote; notas de versão |
| **Complexidade** | Média |
| **Aceite** | Todos os testes, metas de CPU e GPU na máquina de referência, partida completa sem travar |
| **Riscos** | Acabar o prazo com sistema novo pela metade. Por isso nada novo entra aqui |
| **O que dá para cortar** | Nada. Se faltar tempo, corta-se antes |

## Prioridades

Notas minhas, de 1 (baixo) a 3 (alto). Em impacto, reúso, valor acadêmico e portfólio, alto é bom. No resto, alto é caro.

| Item | Impacto | Reúso | Acadêmico | Portfólio | Código | Arte | Animação | Áudio | Manter | Bugs | Depende de | Prior. |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Som por salas e portas | 3 | 3 | 3 | 3 | 2 | 1 | 1 | 1 | 1 | 2 | – | P0 |
| Chuva como cobertura | 3 | 3 | 3 | 3 | 1 | 1 | 1 | 2 | 1 | 1 | Som | P0 |
| Ouvinte com cinco estados | 3 | 3 | 2 | 3 | 3 | 1 | 1 | 2 | 2 | 3 | Som | P0 |
| Jogador ouve pela mesma conta | 3 | 3 | 2 | 2 | 2 | 1 | 1 | 2 | 1 | 2 | Som | P0 |
| Painel "por quê" | 2 | 3 | 3 | 3 | 1 | 1 | 1 | 1 | 1 | 1 | Ouvinte | P0 |
| Arte e som finais do Ouvinte | 3 | 1 | 1 | 3 | 2 | 3 | 3 | 3 | 2 | 2 | Thiago, Felipe | P0 |
| Telefone | 3 | 2 | 2 | 3 | 2 | 1 | 1 | 1 | 1 | 1 | Puzzle | P1 |
| Legendas de som | 2 | 3 | 2 | 2 | 1 | 1 | 1 | 1 | 1 | 1 | Áudio | P1 |
| Memória de portas | 2 | 2 | 2 | 2 | 1 | 1 | 1 | 1 | 1 | 1 | Ouvinte | P1 |
| Reconstituição | 3 | 2 | 3 | 3 | 2 | 2 | 1 | 1 | 2 | 1 | Escritório | P1 |
| Vizinha de Cima | 2 | 2 | 1 | 2 | 1 | 1 | 1 | 2 | 1 | 1 | Som | P2 |
| Ritmo | 1 | 2 | 2 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | Teste | P2 |
| Zelador | 3 | 1 | 2 | 3 | 3 | 3 | 3 | 2 | 3 | 3 | Visão | Depois |
| Visão com luz | 2 | 2 | 2 | 2 | 3 | 1 | 1 | 1 | 2 | 3 | – | Depois |
| Diretor completo | 1 | 2 | 2 | 2 | 2 | 1 | 1 | 1 | 2 | 2 | Criaturas | Depois |
| Imitador | 2 | 1 | 1 | 2 | 2 | 1 | 1 | 3 | 2 | 2 | Som | Depois |

**Impacto e esforço**

| | Pouco esforço | Muito esforço |
|---|---|---|
| **Muito impacto** | Chuva como cobertura, som por salas, telefone, Reconstituição | Ouvinte, arte e som finais, Zelador |
| **Pouco impacto** | Painel, legendas, memória de portas, Vizinha, ritmo | Visão com luz, diretor completo, Imitador |

O melhor retorno está em **chuva, salas e telefone**: um sistema de som sustenta os três. Painel e legendas têm pouco impacto direto, mas ficam: um é como se ajusta o jogo, o outro é quem pode jogar.

## O que NÃO devemos implementar agora

| Ideia | Por quê | Quando rever |
|---|---|---|
| Visão, luz e contraste | É a parte mais cara e não testa o diferencial | Primeira criatura que enxergue |
| Zelador e memória de objetos | Pede visão, animação e objetos com estado | Depois do TCC |
| Diretor de tensão completo | Uma criatura em prédio pequeno já tem ritmo pela ronda | Se o teste mostrar tédio ou cansaço |
| Perseguidor persistente | O Ouvinte em um prédio pequeno já faz esse papel | Versão comercial |
| Esquadrão e papéis de grupo | Só fazem sentido com várias criaturas que andam | Versão comercial |
| Ecossistema com relações e território | O mesmo motivo, com mais custo | Versão comercial |
| Pegadas visíveis | O Ouvinte não vê. O sapato que range custa um cronômetro | Com a primeira criatura que enxergue |
| Sanidade com sons falsos | Quebra a confiança no ouvido, que é a habilidade do jogo | Depois de o som estar provado |
| Imitador | Mesmo problema, com mais áudio | Versão comercial |
| Mapa de probabilidade | Com cinco salas, a diferença não aparece | Prédios grandes |
| StateTree, EQS e Gameplay Tags | Custo de aprender e manter sem ganho com uma criatura | Gatilhos em [ARCHITECTURE](ARCHITECTURE.md#comparação-dos-modelos) |
| Aprendizado de máquina e LLM | Sem dados, sem controle e difícil de explicar | Nunca, neste jogo |

## De onde vieram as etapas

O documento original propunha dez marcos. Eles foram fundidos porque cada etapa precisa terminar em algo jogável.

| Marco original | Aqui |
|---|---|
| M0 Auditoria e fundação | Auditoria feita, em [AUDIT](AUDIT.md). A fundação entra no começo do M1 |
| M1 Primeira criatura funcional, M2 Audição e clima | M1, sem visão |
| M3 Memória e investigação | Dividido entre M1 e M2 |
| M4 Interação ambiental | Portas no M1 e telefone no M2 |
| M5 Inteligência coletiva | M5, só com chamado |
| M6 Diretor de tensão | M6, só se o teste pedir |
| M7 Integração psicológica | M4, sem sanidade |
| M8 Polimento | M3 e M7 |
| M9 Experimentais | Depois do TCC |

## Riscos gerais

| Risco | Chance | Efeito | Resposta |
|---|---|---|---|
| O jogador não percebe a regra | Média | Alto | Teste antes da arte |
| Ficar parado sempre vence | Média | Alto | A ronda passa por todas as salas, respirar faz ruído e a chuva acaba |
| Primeiro personagem de artista atrasa | Média | Alto | O boneco provisório provou o caminho. Falta decidir quem anima e fazer um corpo do Thiago passar por ele ainda no primeiro terço |
| Som que o jogador ouve diferente do que ela ouve | Média | Alto | A mesma conta alimenta os dois |
| Planta real quebra as regras do som | Média | Médio | T31 roda no mapa novo |
| Resto do jogo não cabe em 3 meses | Alta | Alto | Corte proposto em [ROADMAP](../ROADMAP.md) |
| Perder trabalho que ainda não foi enviado | Média | Alto | Enviar a `main` ao GitHub depois de cada merge ([D-026](../DECISIONS.md#d-026-repositório-público-no-github)) |
