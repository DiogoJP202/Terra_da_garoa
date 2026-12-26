# Arquitetura da IA

> **O M1 está no código** e espera o teste com jogadores. Visão e memória do ambiente continuam propostas. O que funciona hoje está em [GAMEPLAY_SYSTEMS](../GAMEPLAY_SYSTEMS.md).

A regra do som está em [SOUND](SOUND.md). As decisões estão registradas em [DECISIONS](../DECISIONS.md), de D-018 a D-024. As explicações passo a passo estão em [STUDY](STUDY.md), e a ordem para ler o código, em [CODE_GUIDE](../CODE_GUIDE.md#9-som).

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
  C -- "registro" --> D["Painel e log"]
```

O ruído entra de um lado e o indício sai do outro. Entre os dois, o autor do ruído se perde de propósito: a criatura não tem como trapacear, nem por engano de quem programa.

## Dependências

**Diagrama: dependências entre sistemas**

```mermaid
flowchart TD
  Prototype --> Enemy
  Prototype --> Character
  Prototype --> Sound
  Prototype --> Weather
  Enemy --> Sound
  Weather --> Sound
```

- `Sound/` não conhece ninguém.
- `Enemy/` só conhece `Sound/`. O jogador, a câmera e o protótipo ficam fora do alcance dela.
- `Weather/` só conhece `Sound/`. A criatura não sabe que chove: ela só ouve menos.
- `Character/` ainda não conhece o som. Quem junta passos e ouvido ao personagem é `ATDGPrototypeVisitor`, só neste mapa.
- **Um teste confere (T32).** Ele lê os `#include` e também procura, em `Enemy/`, nomes que entregariam a posição exata de alguém, como `GetPlayerPawn`.

## Peças do M1

| Peça | Responsabilidade | Vive com | Testes |
|---|---|---|---|
| `Sound/TDGSoundRules.h` | Contas puras: margem, erro do lugar, volume e abafamento | – | Valores diretos |
| `Sound/TDGSoundPath.h` | Menor caminho pelas aberturas | – | Valores diretos |
| `Sound/UTDGSoundSubsystem` | Guarda salas, aberturas, ouvintes e fontes ligadas; recebe ruídos e entrega indícios | O mapa | Mundo de teste |
| `Sound/ATDGRoomVolume` | Diz a qual sala um ponto pertence; marca a rua | O mapa | Mapa válido |
| `Sound/UTDGPortalComponent` | Estado e perda de uma abertura; leva ao dono dela o pedido de abrir | A porta ou janela | Mundo de teste |
| `Sound/ATDGPassage` | Vão sem porta | O mapa | Mapa válido |
| `Sound/UTDGNoiseConfig` | Alcance e áudio de cada tipo de ruído | Data Asset | Mundo de teste |
| `Sound/UTDGFootstepComponent` | Transforma distância andada em ruído | Quem anda | Mundo de teste |
| `Sound/UTDGEarComponent` | Toca cada ruído para quem joga, com o volume da margem | O personagem jogável | Mundo de teste |
| `Enemy/TDGEvidence.h` | Indício e memória: juntar, enfraquecer, esquecer, acostumar | – | Valores diretos |
| `Enemy/TDGEnemyRules.h` | Próximo estado | – | Valores diretos |
| `Enemy/ATDGEnemyController` | Escolhe o que seguir e faz o que cada estado pede | A criatura | Mapa |
| `Enemy/ATDGEnemy` | Corpo: anda, esbarra em porta, faz som, sente quem está ao alcance | O mapa | Mapa |
| `Enemy/UTDGEnemyProfile` | Números de cada criatura | Data Asset | Mundo de teste |
| `Weather/ATDGWeatherActor` | Liga a chuva; sorteia relâmpago e trovão; faz o clarão | O mapa | Mundo de teste |

- **Passos ficam em `Sound/`,** não em `Character/` como no plano. A criatura também dá passos, e `Enemy/` não pode incluir `Character/`.
- **Limpeza:** cada peça se registra no som ao nascer e sai ao morrer. O sistema de som não segura referências fortes.
- **Atualização:** por evento e por timer. `Tick` só no que é contínuo: o movimento, que a Unreal já faz, e os passos, que somam a distância andada.
- **Blueprint:** classes derivadas escolhem malha, sons e Data Assets. As regras ficam em C++.
- **Módulos da engine:** `AIModule` e `NavigationSystem` ([D-022](../DECISIONS.md#d-022-navegação-e-portas-da-criatura)). Nenhum plugin novo.

**O que aconteceu com as 23 peças do documento original**

| Sugerido | Aqui |
|---|---|
| Componentes de sentidos, memória e suspeita | Funções puras e dados dentro do controller |
| Comunicação | O chamado é um ruído comum |
| Interação do inimigo | Só portas: ela encosta e abre |
| Avaliador de nota, planejador e coordenador de busca | Uma função de nota e até três pontos sorteados na sala |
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
| **Depende de** | Nada | Nada | Som, navegação | Som | Som |
| **Guarda** | Salas, aberturas, ouvintes, fontes ligadas | Estado e perda | Até 8 indícios, estado, alvo, costume | Perfil | Se chove, próximo trovão |
| **Recebe** | Ruídos; fonte que liga ou desliga | Abrir, fechar, pedido para abrir | Indícios, toque, chegada, falha de rota | Ordens | Chove ou não, semente |
| **Emite** | Indício para cada ouvinte; ruído exato para o áudio e o registro | "Mudei" e "alguém quer passar" | Troca de estado, o que segue, encontrão, captura, desistência | Passos, gritos, porta em que esbarrou | Relâmpago, trovão |
| **Funções públicas** | Emitir ruído, registrar, medir, consultar salas | Mudar estado, ler perda | Receber indício, ler estado, alvo e memória | Velocidade, gritar, sentir quem está perto | Ligar ou parar a chuva |
| **Atualiza** | Por evento | Por evento | Por evento e timers. O tato, dez vezes por segundo | Movimento da Unreal | Por timer |
| **Limpa** | Remove quem se desregistra | Sai do registro ao ser destruída | Para tudo ao perder o corpo | Nada a limpar | Para a chuva e o timer |
| **Blueprint** | Nada | Perda por instância | Nada | Aparência e perfil, em classe derivada | Intervalos e clarão, no mapa |
| **Testes** | T02 a T05, T28, T29 | T31 | T06 a T09, T34 | T17, T26, T27, T33 | T04, T05, T22 |
| **Risco maior** | Sala mal desenhada | Estado diferente do visual | Regra difícil de ler | Travar em porta | Nível que não combina com o áudio |
| **Manutenção** | Baixa | Baixa | Média | Média | Baixa |

## Dados que circulam

Três tipos, um para cada etapa. A cada passagem, some o que o próximo não pode saber. Resumo de `Sound/TDGNoise.h` e `Enemy/TDGEvidence.h`:

```cpp
struct FTDGNoise            // o ruído como aconteceu. Só o áudio e o registro recebem
{
    ETDGNoiseKind Kind;
    FVector Location;       // exato
    float Reach;            // metros
    uint32 EmitterId;       // só para ninguém ouvir a si mesmo
    int32 OriginId;         // número do ruído; os passos de uma caminhada repetem o seu
};

struct FTDGHeardNoise       // o que a criatura recebe
{
    ETDGNoiseKind Kind;     // Unknown quando a margem é pequena
    FVector Place;          // com erro, ou a abertura por onde o som chegou
    float Uncertainty;      // metros
    ATDGRoomVolume* Room;   // sala de onde veio
    int32 OriginId;         // evita contar o mesmo ruído duas vezes
    bool bContinuous;       // continua soando, como uma TV
    FTDGSoundSum Sum;       // a conta, parcela por parcela, para o painel
};

struct FTDGEvidence         // o que ela lembra
{
    FTDGHeardNoise Heard;
    float Strength;         // a margem, já com o costume
    double Time;
    bool bTouch;            // veio do tato, não do ouvido
};
```

O documento original previa 13 campos. Estes ficaram de fora:

| Campo original | Motivo do corte |
|---|---|
| Direção estimada | Sai do lugar aproximado |
| Confiança e confiabilidade | A força já diz as duas coisas |
| Fonte da percepção | Só há ouvido e tato: `bTouch` basta |
| Política de expiração | Igual para todos, no perfil |
| Estado da investigação | É do controller, que conta os pontos já procurados |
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
  N --> U["Procura em 3 pontos"]
  U --> V["Esquece o que ouviu ali"]
```

- **Força atual** é uma conta feita na hora de ler: `força × 0,5 ^ (idade ÷ 10 s)`. Nada é atualizado a cada quadro.
- **Procurou e não achou:** ela esquece o que tinha ouvido ali, e só um ruído novo a traz de volta. Isso substitui os 20 s sem voltar ao lugar, da proposta, com uma lista a menos para manter.
- **TV já conferida** não a chama de novo até ser desligada e ligada.
- **Costume:** cada vez que uma porta ou TV, na mesma sala, não dá em nada, ela vale 60% do que valia. O mínimo é 30%, e volta ao normal em 3 minutos. Com passos ela não se acostuma: alguém andando é sempre novidade.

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
  Escuta --> Investiga: ruído médio, ou já ouviu à porta
  Ronda --> Caca: ruído forte
  Escuta --> Caca: ruído forte
  Investiga --> Caca: ruído forte
  Investiga --> Escuta: chegou à porta, ou 3 pontos sem nada
  Caca --> Investiga: chegou e não há ruído novo
  Caca --> Escuta: chegou à porta da rua
  Caca --> Ataca: encostou em alguém
  Ataca --> Caca: errou
  Ataca --> [*]: pegou
```

**Encostar vale em qualquer estado.** Na primeira vez da partida, ela grita, dá 1,2 s de folga e caça. Nas outras, ataca.

**Diagrama: tomada de decisões**

```mermaid
flowchart TD
  A["Ouviu um ruído"] --> B{"Já segue outro?"}
  B -- não --> T["Segue este"]
  B -- sim --> D{"Está caçando, ou já chegou aonde ia?"}
  D -- "sim, e passa de 3 m" --> T
  D -- "não, ou é fraco" --> C{"Nota 30% melhor que a do atual?"}
  C -- não --> K["Continua, mas lembra deste"]
  C -- sim --> T
  T --> M{"Margem"}
  M -- "até 3 m" --> L["Escuta"]
  M -- "3 a 8 m" --> I["Investiga"]
  M -- "acima de 8 m" --> H["Caça"]
```

- **Nota de um indício:** força restante, que conta até 8 m, vezes proximidade: a 10 m, vale a metade. The Last of Us usa o mesmo tipo de conta para escolher lugares.
- **A regra dos 30%** vale a caminho de um lugar. Evita que ela fique indecisa entre dois ruídos parecidos.
- **Caçando, vale o último ruído.** Ela larga até uma porta batida para ir atrás de passos mais novos. Sem isso, chegaria aonde você estava, e não aonde você está fazendo barulho.
- **O próximo estado sai de uma função pura:** recebe o estado e a situação, devolve o novo estado. Dá para testar sem abrir um mapa.

```cpp
ETDGEnemyState NextState(ETDGEnemyState Current, const FTDGEnemySituation& Now, float InvestigateAbove, float HuntAbove);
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
  Note over C,P: Sem sair do lugar por 3 s: refaz a rota. De novo: desiste
```

- **O NavMesh é fixo** e passa pelos vãos. A folha da porta não o corta.
- **Ela acha a porta encostando nela.** Combina com uma criatura cega e dispensa um link de navegação: quando a malha já atravessa o vão, a rota não é obrigada a usar o link.
- **O ajuste padrão da Unreal não serve para portas de 0,90 m.** Ele reserva 38 cm de cada lado, e nenhuma das 25 rotas testadas por porta passou. Com raio de 32 cm e malha de 5 cm, passaram todas. O ajuste está em `Config/DefaultEngine.ini` ([D-022](../DECISIONS.md#d-022-navegação-e-portas-da-criatura)).
- **Onde ela não entra, ela escuta.** Se o ruído veio da rua ou por uma janela, ela vai até a abertura e fica ali enquanto houver barulho do outro lado.
- **A porta só fica aberta ou fechada no M1,** e ela deixa abertas as que atravessa. A porta encostada quase não mudou a [simulação](PROTOTYPE.md#portas-que-ficam-como-foram-deixadas).
- **Se não sair do lugar em 3 s,** ela refaz a rota. Na segunda vez, desiste e volta à ronda. Isso fica no registro, com o nome da abertura mais próxima.
- **O M1 tem uma porta própria,** hoje `ATDGOpening`, que fica como foi deixada. A do mapa de câmera fecha sozinha, e nas portas de dentro isso apagaria a consequência de esquecê-las abertas. A da rua é a exceção: `SpringSeconds` a fecha depois de 3 s ([D-024](../DECISIONS.md#d-024-a-porta-da-rua-se-fecha-sozinha)). Em 25/12/2026 ela virou a porta definitiva e ganhou trancas ([D-035](../DECISIONS.md#d-035-porta-trancada-segura-os-dois)).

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
| Unreal Insights, testes automatizados | Usar | Medir e conferir |
| Visual Logger | Adiar | O painel e o log já mostram cada conta. Deve ajudar quando houver duas criaturas |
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

**Meta provisória:** 0,5 ms de CPU para toda a IA, com uma criatura. **Cumprida.** Medição de 24/12/2026, no mapa da criatura, no pacote e na máquina de referência, com ela caçando o tempo todo. Cada rodada tem 60 s, em seis câmeras:

| Situação | CPU por quadro, média | 95% dos quadros ficam abaixo de | GPU em 360 linhas, mediana de cada câmera |
|---|---|---|---|
| Seco, duas rodadas | 0,27 e 0,27 ms | 0,35 e 0,36 ms | 4,0 a 4,5 ms |
| Chuva forte, duas rodadas | 0,27 e 0,27 ms | 0,36 e 0,37 ms | 4,3 a 4,6 ms |
| Chuva forte, sem ela | 0,11 ms | 0,16 ms | 4,3 a 4,6 ms |

- **Ela custa uns 0,16 ms, e quase tudo é para andar.** Ouvir, lembrar, decidir e achar o caminho, somados, dão cerca de 0,01 ms. O resto da conta é o movimento do jogador.
- **A chuva custa uns 0,2 ms de GPU,** e o clarão não aparece na medição. A meta de 8 ms tem folga.
- **O telefone não mudou a conta.** No mapa dele, com a porta de mola, os dois aparelhos e o orelhão, medido em 25/12/2026: os mesmos 0,27 ms no seco e na chuva, duas rodadas de cada, com 95% dos quadros em até 0,37 ms. A GPU fica de 3,9 a 4,8 ms em 360 linhas, mediana de cada câmera, e a de perto do orelhão é a mais leve das sete.
- **A cada 5 s, um quadro sozinho leva de 13 a 19 ms de GPU,** com ou sem ela, no seco e na chuva. A causa não foi procurada.

**Com mais criaturas,** a tabela é aritmética, não medição. Supõe 4 ruídos por segundo do jogador, volume recalculado 5 vezes por segundo e até uma rota por segundo por criatura.

| Criaturas | Margens por segundo | Caminhos de áudio por segundo | Rotas por segundo | Situação |
|---|---|---|---|---|
| 1 | 4 | 5 | 1 | Alvo do TCC |
| 2 | 8 | 10 | 2 | Limite do TCC |
| 5 | 20 | 25 | 5 | Versão comercial |
| 10 | 40 | 50 | 10 | Exige medir |
| 20 | 80 | 100 | 20 | Exige outro desenho |
| 50 | 200 | 250 | 50 | Fora do gênero |

- **O que pesa é mover, não decidir.** Com modelo e animação, o custo sobe e precisa ser medido de novo.
- **Memória não preocupa:** 8 indícios por criatura ocupam menos de 1 KB.
- **Sem níveis de detalhe até 3 criaturas.** Reduzir a IA pela distância da câmera mudaria o comportamento fora do quadro, o que quebra T21 e T24.
- **Fora do quadro continuam iguais:** audição, memória, navegação, passos e chamado. Com câmera fixa, ela pode estar a 2 m do jogador e fora da imagem. Só a animação pode perder qualidade.

## Depuração

O painel existe para responder "por que ela fez isso?" com uma conta, não com um palpite. Abre e fecha com `P`. Um exemplo, com números calculados pela regra:

```
Semente 44279   partida há 21 s
Ela: INVESTIGA há 0,8 s

Seguindo: corrida, porta do escritório, há 0,8 s
    12,0 x 1,5 - 5,4 - 6,0 - 0,0 = 6,6: vai conferir

Memória: força, e quanto vale ir lá
    TV, recepção: 2,1, 15%
    corrida, porta do escritório: 6,2, 70%

Não chegou até ela
    alcance x audição - caminho - portas - barulho de fundo
    passo leve: 2,0 x 1,0 - 5,3 - 6,0 - 0,0 = -9,3
```

| Pergunta | Onde está a resposta |
|---|---|
| Por que ela me encontrou? | Linha "Seguindo", com a conta |
| Por que não me encontrou? | Lista "Não chegou até ela" |
| De onde veio essa informação? | Tipo e lugar do indício |
| Ela me viu? | Não se aplica: é cega |
| Recebeu de outra criatura? | Tipo "chamado", a partir do M5 |
| Está usando memória antiga? | Idade e força do indício |
| A chuva interferiu certo? | Último termo da conta |
| Está usando informação indevida? | Todo destino tem um indício ligado a ele. O teste T07 confere |
| Por que mudou de decisão? | Linha `estado` do log, com o que a fez mudar |
| Por que ficou presa na porta? | Evento "sem progresso", com o nome da porta |

- **Três saídas:** o painel; o log do jogo, com uma linha `Criatura;` por acontecimento; e dois CSV em `Saved/Playtests`, um com uma linha por partida e outro com os acontecimentos. As colunas estão em [TESTING](../TESTING.md#dados-da-criatura).
- **Repetição:** a semente aparece no painel e no log. Digite `TDG.Seed <número>` no console e aperte `R` para repetir o sorteio daquela partida.
- **Fora do jogo final:** painel, semente e registro vivem em `Prototype/`, que será descartada.
