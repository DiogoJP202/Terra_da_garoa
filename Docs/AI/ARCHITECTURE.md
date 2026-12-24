# Arquitetura da IA

> **Proposta. O M1 está em implementação,** com direção e plano aprovados em 24/12/2026. O que já funciona está em [GAMEPLAY_SYSTEMS](../GAMEPLAY_SYSTEMS.md). O código deste documento é conceitual.

A regra do som está em [SOUND](SOUND.md). As decisões estão registradas em [DECISIONS](../DECISIONS.md), de D-018 a D-021. As explicações passo a passo estão em [STUDY](STUDY.md).

## Visão geral

**Diagrama: arquitetura geral**

```mermaid
flowchart LR
  subgraph Fontes
    J["Passos do jogador"]
    O["Portas, TV, telefone"]
    W["Chuva e trovão"]
  end
  J -- "ruído" --> S["UTDGSoundSubsystem"]
  O -- "ruído e estado" --> S
  W -- "nível na rua" --> S
  S -- "indício" --> C["ATDGEnemyController"]
  C -- "ordens" --> E["ATDGEnemy"]
  E -- "passos e chamado" --> S
  S -- "volume e abafamento" --> A["Áudio do jogador"]
  C -- "registro" --> D["Painel e CSV"]
```

O ruído entra de um lado e o indício sai do outro. Entre os dois, o autor do ruído se perde de propósito: a criatura não tem como trapacear, nem por engano de quem programa.

## Dependências

**Diagrama: dependências entre sistemas**

```mermaid
flowchart TD
  Prototype --> Enemy
  Prototype --> Weather
  Prototype --> Character
  Enemy --> Sound
  Weather --> Sound
  Character --> Sound
```

- `Sound/` não conhece ninguém.
- `Enemy/` não conhece o jogador, a câmera nem o protótipo.
- Um teste lê os `#include` e falha se essas regras forem quebradas (T32).

## Peças do M1

| Peça | Responsabilidade | Vive com | Testes |
|---|---|---|---|
| `Sound/TDGSoundRules.h` | Contas puras: caminho, margem, reação, erro, fundo | – | Valores diretos |
| `Sound/UTDGSoundSubsystem` | Guarda salas, aberturas, ouvintes e fontes contínuas; recebe ruídos e entrega indícios | O mapa | Mundo de teste |
| `Sound/ATDGRoomVolume` | Diz a qual sala um ponto pertence; marca a rua | O mapa | Mapa válido |
| `Sound/UTDGPortalComponent` | Estado e perda de uma abertura; avisa quando muda | A porta ou janela | Mundo de teste |
| `Sound/UTDGNoiseConfig` | Tabelas de alcance, perda e clima | Data Asset | Valores coerentes |
| `Sound/UTDGFootstepComponent` | Transforma distância andada em som e ruído | Quem anda | Mundo de teste |
| `Sound/UTDGEarComponent` | Toca cada ruído para quem joga, com o volume da margem | O personagem jogável | Mundo de teste |
| `Weather/ATDGWeatherActor` | Nível da chuva e trovões | O mapa | Mundo de teste |
| `Enemy/TDGEvidence.h` | Indício e contas de memória: juntar, enfraquecer, esquecer | – | Valores diretos |
| `Enemy/TDGEnemyRules.h` | Próximo estado e nota de cada indício | – | Valores diretos |
| `Enemy/ATDGEnemyController` | Memória, estado e ordens de movimento | A criatura | Mapa |
| `Enemy/ATDGEnemy` | Corpo: anda, abre porta, faz som, ataca | O mapa | Mapa |
| `Enemy/UTDGEnemyProfile` | Números de cada criatura | Data Asset | Valores coerentes |

- **Passos ficam em `Sound/`,** não em `Character/` como no plano. A criatura também dá passos, e `Enemy/` não pode incluir `Character/`.
- **Limpeza:** cada peça se registra no som ao nascer e sai ao morrer. O sistema de som não segura referências fortes.
- **Atualização:** por evento e por timer. O único `Tick` é o de movimento, que a Unreal já faz.
- **Blueprint:** classes derivadas escolhem malha, sons e Data Assets. As regras ficam em C++.
- **Módulos da engine:** `AIModule` e `NavigationSystem` entram no `Build.cs` durante o M1. Nenhum plugin novo.

**O que aconteceu com as 23 peças do documento original**

| Sugerido | Aqui |
|---|---|
| Componentes de sentidos, memória e suspeita | Funções puras e dados dentro do controller |
| Comunicação | O chamado é um ruído comum |
| Interação do inimigo | Só portas: ela encosta e abre |
| Avaliador de nota, planejador e coordenador de busca | Uma função de nota e uma lista de pontos |
| Perfis de sentidos e de relações | Um perfil por criatura |
| Diretor de tensão | Só se o teste pedir (M6) |
| Subsistema de evidências | Cada criatura guarda os seus. Um lugar global abriria caminho para consciência coletiva |
| Subsistema de clima | Um ator por mapa, como já é o estilo visual |
| Mundo, sala e portal acústicos | Ficam, com nomes mais simples |
| Emissor de ruído e pegadas | Uma função do sistema de som e o componente de passos |
| Visibilidade e sanidade | Fora do TCC |
| Objeto interativo | Já existe: `ITDGInteractable` |

### Ficha dos sistemas

Só os que guardam estado. As regras puras e os Data Assets não têm ciclo de vida.

| | Som | Abertura | Controller | Corpo | Clima |
|---|---|---|---|---|---|
| **Limite** | Não decide reação | Não conhece quem a usa | Não calcula acústica | Não decide | Não conhece a criatura |
| **Dono** | O mundo | A porta ou janela | A criatura | O mapa | O mapa |
| **Tempo de vida** | O mapa aberto | O da porta | O da criatura | Até o mapa fechar | O mapa aberto |
| **Depende de** | Nada | Som | Som | Som, navegação | Som |
| **Guarda** | Salas, aberturas, ouvintes, fontes, fundo por sala | Estado, perda, duas pontas | Até 8 indícios, estado, lugares vistos, costume | Velocidade, sala atual | Nível, próximo trovão |
| **Recebe** | Ruídos, mudança de abertura e de clima | Abrir, fechar | Indícios, chegada, falha de rota | Ordens | Horários do mapa |
| **Emite** | Indício para cada ouvinte, volume para o áudio | "Mudei" | Troca de estado, motivo | Passos, chamado, golpe | Nível, relâmpago, trovão |
| **Funções públicas** | Emitir ruído, registrar, consultar caminho | Mudar estado, ler perda | Receber indício, ler o motivo | Ir até, abrir, atacar | Mudar clima |
| **Atualiza** | Por evento | Por evento | Por evento e timer de 0,2 s | Movimento da Unreal | Por timer |
| **Limpa** | Remove quem se desregistra | Sai do registro ao ser destruída | Zera ao perder o corpo | Solta a rota | Para os timers |
| **Blueprint** | Só leitura e emitir ruído | Perdas por instância | Nada | Malha, sons, animação | Curvas e horários |
| **Testes** | T02 a T05, T28, T29 | T31 | T06 a T09, T34 | T17, T26, T27, T33 | T22 |
| **Risco maior** | Sala mal desenhada | Estado diferente do visual | Regra difícil de ler | Travar em porta | Nível que não combina com o áudio |
| **Manutenção** | Baixa | Baixa | Média | Média | Baixa |

## Dados que circulam

```cpp
// Conceitual, para explicar o contrato.
struct FTDGNoise
{
    FVector Location;
    float Reach;           // metros
    ETDGNoiseKind Kind;
    int32 EmitterId;       // só para ninguém ouvir a si mesmo; não sai do sistema de som
    int32 OriginId;        // número do ruído; um chamado repete o do ruído que o causou
};

struct FTDGEvidence
{
    FVector Place;         // aproximado
    float Uncertainty;     // metros
    double Time;
    float Strength;        // a margem, em metros
    ETDGNoiseKind Kind;    // Unknown quando a margem é pequena
    int32 OriginId;        // evita contar o mesmo ruído duas vezes
};
```

O documento original previa 13 campos. Seis bastam para o M1:

| Campo original | Motivo do corte |
|---|---|
| Direção estimada | Sai do lugar aproximado |
| Confiança e confiabilidade | A força já diz as duas coisas |
| Fonte da percepção | Só existe audição |
| Política de expiração | Igual para todos, no perfil |
| Estado da investigação | Fica na lista de lugares já vistos |
| Informante | Entra no M5, com a segunda criatura |

## Memória

**Diagrama: fluxo de evidências**

```mermaid
flowchart TD
  I["Indício novo"] --> D{"Origem já conhecida?"}
  D -- sim --> R["Renova hora e força"]
  D -- não --> G["Guarda, até 8"]
  R --> E["Perde metade da força a cada 10 s"]
  G --> E
  E --> N["Nota escolhe o que seguir"]
  E -- "abaixo de 0,5 m" --> F["Esquece"]
  N --> U["Procura em até 3 pontos"]
  U --> V["Não volta lá por 20 s"]
```

- **Força atual** é uma conta feita na hora de ler: `força × 0,5 ^ (idade ÷ 10 s)`. Nada é atualizado a cada quadro.
- **Lugar já visto** não é investigado de novo por 20 s, a menos que venha um ruído mais forte dali.
- **Costume:** cada vez que um mesmo tipo de ruído, no mesmo lugar, não dá em nada, ele vale 60% do que valia. O mínimo é 30%, e volta ao normal em uns 3 minutos.

**Simples ou probabilística?** Um mapa de probabilidade por sala, como o de The Last of Us, faz a busca parecer melhor em prédios grandes. Com 5 salas, a diferença quase não aparece. Recomendo começar pelo simples e subir só se os testes mostrarem a criatura andando sem sentido.

### Memória do ambiente (M2)

A criatura lembra como deixou cada porta. Ao passar, compara. Se mudou, isso vira um indício ali, e ela procura nas salas vizinhas.

- Só vale para portas que ela mesma tocou. Mudança que ela não poderia conhecer não conta (T13 e T14).
- Fechar a porta atrás de si passa a ser uma ação com consequência.
- É a versão barata da "gaveta aberta". Em Splinter Cell: Blacklist, o autor aponta esse tipo de percepção como o sistema de melhor retorno pelo esforço.
- Gavetas, luzes e objetos esperam uma criatura que enxergue.

### Adaptação ao jogador

O "aprendizado" do M1 é só o costume. Ele não lê os comandos, não usa mortes anteriores e volta a zero no ponto seguro.

| Técnica | O que daria | Decisão |
|---|---|---|
| Contador com esquecimento | Distração repetida rende menos | **M1**, é o costume |
| Pesos por lugar | Passa mais vezes onde já ouviu algo | M2, se o teste pedir |
| Regra condicional | Destrava um comportamento, como em Alien: Isolation | Depois do TCC |
| Nota (Utility) | Combina os itens acima | Já existe para escolher indício |
| Probabilidade ou estatística | Previsão de rota | Difícil de explicar ao jogador |
| Aprendizado de máquina | Adaptação sem regra escrita | Descartado: exige dados, não se explica e não se ajusta à mão |

## Decisão

**Diagrama: máquina de estados**

```mermaid
stateDiagram-v2
  state "Caça" as Caca
  [*] --> Ronda
  Ronda --> Escuta: pausa ou ruído fraco
  Escuta --> Ronda: silêncio
  Ronda --> Investiga: ruído médio
  Escuta --> Investiga: ruído médio
  Ronda --> Caca: ruído forte ou encontrão
  Escuta --> Caca: ruído forte
  Investiga --> Caca: ruído forte
  Investiga --> Escuta: 3 pontos sem nada
  Caca --> Investiga: chegou e não há ruído novo
  Caca --> Ataca: algo ao alcance do braço
  Ataca --> Caca: errou
```

**Diagrama: tomada de decisões**

```mermaid
flowchart TD
  A{"Algum indício na memória?"} -- não --> R["Ronda, com pausas de escuta"]
  A -- sim --> B["Nota de cada indício"]
  B --> C{"30% melhor que o atual?"}
  C -- não --> K["Continua o que estava fazendo"]
  C -- sim --> T["Troca de alvo"]
  T --> M{"Margem"}
  M -- "até 3 m" --> L["Escuta"]
  M -- "3 a 8 m" --> I["Investiga"]
  M -- "acima de 8 m" --> H["Caça"]
```

- **Nota de um indício:** força restante × novidade × proximidade, cada uma entre 0 e 1. The Last of Us usa o mesmo tipo de conta para escolher lugares.
- **A regra dos 30%** evita que ela fique indecisa entre dois ruídos parecidos.
- **O próximo estado sai de uma função pura:** recebe o estado e a situação, devolve o novo estado. Dá para testar sem abrir um mapa.

```cpp
// Conceitual.
ETDGEnemyState NextState(ETDGEnemyState Current, const FTDGEnemySituation& Now, const UTDGEnemyProfile& Profile);
```

### Comparação dos modelos

Avaliação minha, de 1 (fraco) a 3 (bom), para este projeto e este prazo. Não é medição.

| Modelo | Começar | Desempenho | Depurar | Configurar | Blueprint | Flexível | Emergência | Escala | Manter | Aprender | Escopo | UE 5.7.4 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Estados em C++ (FSM) | 3 | 3 | 2 | 1 | 1 | 1 | 1 | 1 | 2 | 3 | 3 | 3 |
| Estados hierárquicos (HSM) | 2 | 3 | 2 | 1 | 1 | 2 | 1 | 2 | 2 | 2 | 2 | 3 |
| Behavior Tree | 2 | 3 | 3 | 3 | 3 | 2 | 2 | 2 | 2 | 2 | 2 | 3 |
| StateTree | 2 | 3 | 3 | 3 | 3 | 3 | 2 | 3 | 2 | 2 | 2 | 3 |
| Só nota (Utility) | 2 | 2 | 1 | 2 | 2 | 3 | 3 | 3 | 1 | 2 | 1 | 2 |
| GOAP | 1 | 2 | 1 | 1 | 1 | 3 | 3 | 3 | 1 | 1 | 1 | 1 |
| HTN | 1 | 3 | 2 | 1 | 1 | 3 | 3 | 3 | 1 | 1 | 1 | 1 |
| **Estados em C++ com nota** | 3 | 3 | 3 | 2 | 1 | 2 | 2 | 2 | 3 | 3 | 3 | 3 |

**Sua hipótese, StateTree com Utility, é boa para várias criaturas.** Na 5.7.4 os plugins não são beta e já trazem escolha de estado por nota. Para uma criatura com cinco estados, ela custa dois plugins, um asset binário que não aparece no diff e testes mais lentos.

**Quando trocar:** a criatura passar de 8 estados, o Luiz precisar editar o fluxo, ou outra criatura pedir uma estrutura diferente. A troca fica no controller, porque som, memória e corpo não sabem como a decisão é tomada.

## Portas e navegação

**Diagrama: interação com objetos**

```mermaid
sequenceDiagram
  participant C as Controller
  participant N as NavMesh
  participant P as Porta
  participant S as Som
  C->>N: rota até o indício
  N-->>C: caminho que atravessa o vão
  P-->>C: encostou em uma porta fechada
  C->>P: abrir, cerca de 1 s
  P->>S: ruído de 6 m e nova perda
  C->>N: continuar a rota
  Note over C,P: Sem sair do lugar por 3 s: refaz a rota uma vez, depois desiste
```

- **O NavMesh é fixo** e passa pelos vãos. A folha da porta não o corta.
- **Ela acha a porta encostando nela.** Combina com uma criatura cega e dispensa um link de navegação: quando a malha já atravessa o vão, a rota não é obrigada a usar o link.
- **O ajuste padrão da Unreal não serve para portas de 0,90 m.** Ele reserva 38 cm de cada lado, e nenhuma das 25 rotas testadas por porta passou. Com raio de 32 cm e malha de 5 cm, passaram todas. O teste foi feito em um projeto descartável.
- **A porta só fica aberta ou fechada no M1,** e ela deixa abertas as que atravessa. A porta encostada quase não mudou a [simulação](PROTOTYPE.md#portas-que-ficam-como-foram-deixadas).
- **Se não sair do lugar em 3 s,** ela refaz a rota. Na segunda vez, desiste e volta à ronda. Isso fica no registro.
- **A porta do protótipo atual não serve:** ela fecha sozinha quando qualquer personagem se afasta. O M1 cria uma porta de teste com estados, e a definitiva vem com a Fase 2.

**Proteção dos puzzles.** Todo objeto que uma criatura pode mexer tem uma categoria:

| Categoria | A criatura pode |
|---|---|
| Livre | Abrir, fechar, desligar, derrubar |
| Protegido | Mudar o estado, mas não mover nem destruir |
| Essencial | Nada. É o padrão para itens de puzzle |

**Reservas** (dois inimigos no mesmo objeto) só entram com duas criaturas que andam. Até lá, a regra "um ataque por vez" basta.

## Visão, quando chegar a vez

O Ouvinte é cego. Este é o desenho para a primeira criatura que enxergar, depois do TCC.

- **Um ponto só, no peito.** The Last of Us tentou vários pontos do corpo e voltou para um, porque o resultado ficava imprevisível. Splinter Cell: Blacklist usou oito. Começamos por um e somamos a cabeça se a cobertura parcial importar.
- **Detecção gradual:** cone, distância e um raio, dez vezes por segundo, enchendo um medidor interno. O mínimo recomendado é 1 s. Os 0,25 s do documento original não dão tempo de reagir em câmera fixa.
- **Chuva e neblina** limitam a distância máxima, só ao ar livre.
- **Relâmpago** conta como luz forte por um instante: revela o jogador e pode ofuscar a criatura.

**Como saber se o jogador está na luz**

| Opção | Vantagem | Problema |
|---|---|---|
| Ler a imagem da GPU | Igual ao que se vê | Caro e atrasado |
| Volumes marcados à mão | Barato e controlável | Desatualiza quando alguém move uma luz |
| Pontos de amostragem | Preciso | Trabalho por cenário |
| **Luzes registradas** | Acompanha a cena; até 4 raios por vez | Ignora luz refletida |

Recomendo luzes registradas com só três níveis: claro, penumbra e escuro. O visual PSX não deixa o jogador distinguir mais do que isso, e a criatura não deve distinguir o que ele não vê.

## Tecnologias da Unreal 5.7.4

Conferidas no código instalado, não só na documentação on-line, que já descreve versões mais novas.

| Tecnologia | Decisão | Motivo |
|---|---|---|
| AIController, NavMesh (Recast) | Usar | Andar e atravessar portas |
| Navigation Links | Adiar | Úteis para escada ou salto. Para portas, basta encostar |
| Data Assets, World Subsystem, Actor Components | Usar | Já são o padrão do projeto |
| Visual Logger, Unreal Insights, testes automatizados | Usar | Depurar e medir |
| Gameplay Debugger | Adiar | O painel próprio mostra a conta, que é o que falta |
| StateTree | Adiar | Ver os gatilhos em [Comparação dos modelos](#comparação-dos-modelos) |
| Environment Query System | Adiar | Útil para escolher posição pela geometria. Aqui bastam pontos marcados |
| Animation Montages | M3 | Golpe e abrir porta |
| Physical Materials | M2 | Tipo de piso |
| MetaSounds, Audio Modulation | Felipe decide | Não mudam a regra |
| Gameplay Tags | Adiar | Poucos tipos de ruído: um enum basta |
| Audio Volumes | Não usar | As salas do som já fazem esse papel. Dois sistemas divergiriam |
| Audição nativa (`UAISense_Hearing`) | Não usar | Usa distância em linha reta e entrega o autor do som |
| Visão nativa (`UAISense_Sight`) | Rever | Candidata para a primeira criatura que enxergar |
| Sentido próprio (Custom AI Sense) | Não usar | Traria a estrutura do AI Perception sem ganho |
| Behavior Tree e Blackboard | Não usar | Funcionam, mas não ganham de cinco estados em C++ |
| Smart Objects | Não usar | Arrasta Gameplay Abilities, um plugin beta e um experimental |
| Gameplay Ability System | Não usar | Já descartado em D-012 |
| Motion Warping | Não usar | Beta, e a porta se resolve alinhando o corpo |
| Mass Entity, Mass AI | Não usar | Feitos para centenas de agentes |
| Navigation Invokers | Não usar | O mapa é pequeno |
| Game Instance Subsystem | Não usar | Nada da IA atravessa mapas |

## Desempenho

**Meta provisória:** 0,5 ms de CPU para toda a IA, com uma criatura. Ninguém mediu nada ainda. O M1 mede no pacote, com `-TDGBench` e Unreal Insights.

A tabela é aritmética, não medição. Supõe 4 ruídos por segundo do jogador, volume recalculado 5 vezes por segundo e até uma rota por segundo por criatura.

| Criaturas | Margens por segundo | Caminhos de áudio por segundo | Rotas por segundo | Situação |
|---|---|---|---|---|
| 1 | 4 | 5 | 1 | Alvo do TCC |
| 2 | 8 | 10 | 2 | Limite do TCC |
| 5 | 20 | 25 | 5 | Versão comercial |
| 10 | 40 | 50 | 10 | Exige medir |
| 20 | 80 | 100 | 20 | Exige outro desenho |
| 50 | 200 | 250 | 50 | Fora do gênero |

- **O que costuma pesar** é mover e animar personagens, não decidir. Isso também será medido.
- **Memória não preocupa:** 8 indícios por criatura ocupam menos de 1 KB.
- **Sem níveis de detalhe até 3 criaturas.** Reduzir a IA pela distância da câmera mudaria o comportamento fora do quadro, o que quebra T21 e T24.
- **Fora do quadro continuam iguais:** audição, memória, navegação, passos e chamado. Com câmera fixa, ela pode estar a 2 m do jogador e fora da imagem. Só a animação pode perder qualidade.

## Depuração

O painel existe para responder "por que ela fez isso?" com uma conta, não com um palpite.

```
Ouvinte: INVESTIGA há 3,2 s
Seguindo: correr, porta do escritório, há 4,1 s
  12 × 1,5 − 5,4 − 6 − 0 = 6,6 → investigar
Memória:
  correr        porta do escritório   força 5,0   nota 0,71  ← escolhido
  TV            recepção              força 2,1   nota 0,18  (costume 60%)
Descartados:
  andar         4 m, chuva 5          margem −1,5
```

| Pergunta | Onde está a resposta |
|---|---|
| Por que ela me encontrou? | Linha "Seguindo", com a conta |
| Por que não me encontrou? | Lista "Descartados" |
| De onde veio essa informação? | Tipo e lugar do indício |
| Ela me viu? | Não se aplica: é cega |
| Recebeu de outra criatura? | Tipo "chamado", a partir do M5 |
| Está usando memória antiga? | Idade e força do indício |
| A chuva interferiu certo? | Último termo da conta |
| Está usando informação indevida? | Todo destino tem um indício ligado a ele. O teste T07 confere |
| Por que mudou de decisão? | Notas antes e depois, no registro |
| Por que ficou presa na porta? | Evento "sem progresso", com o nome da porta |

- **Três saídas:** painel na tela, Visual Logger com linha do tempo e um CSV por partida.
- **Repetição:** a semente do sorteio vai no registro, então dá para refazer a mesma partida.
- **Fora do jogo final:** tudo isso some no build Shipping.
