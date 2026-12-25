# Criaturas

> **O Ouvinte já caça no protótipo,** no seco. As outras criaturas são propostas. Nomes, aparência e história são do Luiz e da equipe.

A regra do som, que todas usam, está em [SOUND](SOUND.md).

## Pilares

1. **Justa antes de esperta.** Tudo o que ela faz vem de algo que o jogador fez ou podia evitar.
2. **Dá para aprender.** Poucas regras, sempre iguais. O que muda é a situação.
3. **A cidade participa.** Clima, portas e aparelhos mudam o que ela sabe.
4. **Ela erra.** Vai ao lugar errado, perde a pista, desiste.
5. **Ela é audível.** Quem presta atenção sempre sabe o que ela está fazendo.

Uma ideia nova só entra se respeitar os cinco.

## O Ouvinte

Uma criatura cega que caça pelo som. É a primeira porque testa o diferencial do jogo sem exigir visão, luz ou muita animação.

| Estado | O que faz | O que o jogador percebe | Velocidade |
|---|---|---|---|
| Ronda | Anda de sala em sala por 4 a 6 s | Passos e um chamado a cada 4 a 6 s | 1,0 m/s |
| Escuta | Para por 2,5 s e ouve 50% melhor | Silêncio. É a hora de parar também | 0 |
| Investiga | Vai até o ruído e procura em 3 pontos | Passos mais rápidos, porta abrindo | 1,4 m/s |
| Caça | Corre até o último ruído que merecer | Grito de alerta e corrida | 4,4 m/s |
| Ataca | Avisa correndo e agarra 0,6 s depois | Aviso de golpe | 4,4 m/s |

Para comparar, o jogador anda a 1,7 m/s, corre a 3,6 m/s e faz o passo leve a 0,8 m/s. **Correr não escapa dela** ([D-023](../DECISIONS.md#d-023-correr-não-escapa-da-criatura)). O que salva é o silêncio, uma porta entre os dois ou a rua.

**O ritmo é o da brincadeira de estátua:** ande quando ela anda, pare quando ela para.

**Qual ruído ela segue**

- **A caminho de um lugar,** ela só troca por outro que valha 30% mais.
- **Caçando, atacando ou já procurando,** ela vai atrás do último que passar de 3 m de margem, mesmo mais fraco que o anterior.
- **Com ruído na rua ou do outro lado da janela,** ela vai até a abertura e escuta. Continua ali enquanto houver barulho lá fora.

**O que o jogador tem na mão**

| Ação | Efeito |
|---|---|
| Parar quando ela para | Respirar alcança 1 m; ela quase não ouve |
| Fechar uma porta | Tira 6 m de qualquer som e a atrasa cerca de 1 s |
| Ligar a TV | Atrai no começo e depois cobre os passos perto dela |
| Abrir a janela na chuva | Cobre os passos, mas esconde os dela também |
| Esperar o trovão | 2 s para bater uma porta ou correr |
| Correr | Alcança uma porta ou a rua. Em linha reta, ela é mais rápida |
| Sair para a rua | Ela para na porta e escuta |

### Regras de justiça

| # | Regra | Teste |
|---|---|---|
| 1 | Só age por indício, nunca pela posição real do jogador | T07 |
| 2 | Todo ataque tem um aviso que se vê ou se ouve, até durante um trovão | T26, T37 |
| 3 | O primeiro encontrão dá 1,2 s para fugir. No segundo, ela pega | T33 |
| 4 | O chamado dela vence a chuva | T28 |
| 5 | Distração repetida rende menos, mas nunca deixa de funcionar | T34 |
| 6 | Trocar de câmera não muda nada para ela | T21 |

### Aparência e som

Sugestões para a equipe discutir. A função vem antes da forma: a pose precisa mostrar que ela é cega e em que estado está.

- **Pose:** cabeça sempre de lado, como quem encosta o ouvido na parede. Na escuta, o corpo inteiro congela. O protótipo já usa uma pose por estado, com caixas.
- **Silhueta:** legível em 360 linhas, à distância e no escuro.
- **Chamado:** curto, grave e diferente de qualquer som da cidade. É o som mais importante do jogo.
- **Animações mínimas:** parada, andar, correr, escutar, abrir porta e agarrar.
- **Opção mais barata:** corpo em partes rígidas, como nos personagens de PS1, sem deformação de malha. O Thiago decide.

## Outras criaturas

Custo **baixo** é só som e dados. **Médio** pede um comportamento ou efeito visual novo. **Alto** pede corpo animado com um sentido novo.

### As quatro do documento original

| | Conceito e comportamento | Sentidos | Chuva | Como o jogador lida |
|---|---|---|---|---|
| **Zelador** | Cuida do prédio. Fecha portas e janelas, apaga luzes, guarda gavetas e procura quem mexeu | Visão média, audição comum, memória de objetos | Fecha as janelas que você abriu e tira sua cobertura | Desarrumar uma sala o segura nela; a rotina é previsível |
| **Encharcado** | Vive nas áreas molhadas e quase não sai delas | Sente passos na água; surdo no piso seco | Quanto mais chove, maior o território | Andar no seco; fechar a janela ou o registro que alimenta a poça |
| **Imitador** | Grava alguns sons e os repete para atrair | Audição igual à do Ouvinte | A imitação não abafa com porta nem com chuva | Desconfiar do som sempre idêntico; ensinar um som para atrair outra criatura |
| **Observador** | Olha de longe, chama os outros e recua quando é notado | Visão excelente | Chuva forte e neblina o cegam | Escuridão, cortinas, mau tempo |

| | Aparência e som | Relação com as outras | Reaproveita | Falta fazer | Custo |
|---|---|---|---|---|---|
| **Zelador** | Uniforme gasto e molho de chaves, que o anuncia | Ignora o Ouvinte e se irrita com o barulho dele | Som, portas, memória | Visão, objetos com estado, gestos | Alto |
| **Encharcado** | Goteira que para de pingar quando ele está perto | O barulho de água atrai o Ouvinte | Salas, superfícies, chuva | Áreas molhadas, efeito de água | Médio |
| **Imitador** | Quase nunca aparece | Engana o Ouvinte também | Ruídos e alcance | Banco de sons e regras de quando mentir | Médio |
| **Observador** | Figura parada no fundo do quadro, na janela ou no corredor | Chama com um som comum | Som, zonas de câmera | Visão, pontos marcados em cada enquadramento | Médio |

O Observador é quem mais ganha com a câmera fixa: a equipe escolhe em que ponto de cada enquadramento ele pode surgir.

### Cinco propostas novas

| | Conceito e comportamento | Sentidos | Chuva | Como o jogador lida |
|---|---|---|---|---|
| **Vizinha de Cima** | Nunca aparece. Quando ouve você, bate com a vassoura no chão dela, e a batida atrai as outras | Ouve pelo teto, que tira 6 m | No último andar, a chuva no telhado a ensurdece | Provocar em uma sala para atrair o Ouvinte até lá |
| **Carro do Som** | Passa na rua em horário fixo, de madrugada, sem motorista | Nenhum | Com chuva forte, o anúncio não chega dentro | Decorar o horário e agir enquanto ele passa |
| **Telefonista** | Uma voz na linha. Escuta por telefone fora do gancho e faz tocar o aparelho mais próximo do ruído | Ouve pelos telefones | Na tempestade a linha chia e ela ouve menos | Pôr no gancho, ou deixar fora de propósito |
| **Vigia** | Guarda-noturno que ronda com apito e só enxerga sob a luz | Visão só em área clara | Na chuva forte, o apito não chega às outras | Andar no escuro, apagar luzes, esperar a chuva |
| **Infiltrado** | Mora nas manchas de infiltração. Não anda: avança pela parede | Sente ruído nas salas com mancha | Quanto mais chove, mais salas são dele | Evitar a parede manchada; ligar luz forte ou aquecedor |

| | Aparência e som | Relação com as outras | Reaproveita | Falta fazer | Custo |
|---|---|---|---|---|---|
| **Vizinha de Cima** | Chinelo arrastando, rádio baixo, vassoura no teto | Chama sem querer | Tudo do M1 | Sons e três níveis de irritação | Baixo |
| **Carro do Som** | Alto-falante distorcido e luz que varre a parede | Puxa todas para as janelas | Fonte de fundo que se move | Sons e um horário | Baixo |
| **Telefonista** | Voz da equipe, com ruído de linha | Atrai com o toque | Telefones do M2 | Regra de qual aparelho tocar | Baixo |
| **Vigia** | Apito e lanterna fraca | Chama com o apito | Som, ronda, estados | Visão simples, corpo animado | Médio |
| **Infiltrado** | Mancha que cresce, papel de parede descolando | Ninguém chega perto | Salas, chuva | Material da mancha, sons | Médio |

- **Ordem sugerida:** Vizinha de Cima, como extra do TCC. Depois Telefonista, Infiltrado e Zelador.
- **Infiltrado no lugar do Encharcado:** é a mesma ideia sem um corpo que anda. A equipe escolhe um dos dois.
- **Texto do Carro do Som:** precisa ser original. As gravações conhecidas de vendedores de rua têm dono.

## Relações entre criaturas

Cada perfil diz como reage a cada tipo de som: investiga, evita ou ignora. Isso basta para relações desiguais. O Ouvinte pode investigar a vassoura da Vizinha, e a Vizinha nem saber que ele existe.

Não há simulação da cidade. Predação, território e fome, como em Rain World, exigem várias criaturas soltas e ficam para uma versão comercial.

## Comunicação

Não existe canal secreto. O chamado é um som, sujeito à mesma conta de todos os outros.

**Diagrama: comunicação entre criaturas**

```mermaid
sequenceDiagram
  participant A as Criatura A
  participant S as Som
  participant B as Criatura B
  A->>S: chamado de 28 m, de onde ela está
  S->>S: perde metros em portas e chuva
  alt margem acima de 0
    S-->>B: indício "chamado", no lugar de A
    B->>B: vai até A, com metade da força
  else margem 0 ou menos
    S--xB: não ouviu
  end
  Note over B: não repassa o chamado
```

| Problema | Como se evita |
|---|---|
| Consciência coletiva | O chamado diz onde **A** está, nunca onde o jogador está |
| Alerta sem fim | Quem recebe não repassa; cada criatura chama no máximo a cada 8 s |
| Contar duas vezes | O chamado leva o número do ruído que o causou |
| Certeza falsa | Chega com metade da força |
| Mensagem que sempre chega | Porta, distância e chuva podem apagá-la |

O jogador aprende essa língua ouvindo. Mais tarde, pode usá-la contra elas.

## Em grupo

Só vale com duas criaturas que andam, depois do TCC.

- **Um ataque por vez.** Quem não ataca fica a 3 m e ocupa outra saída, nunca todas.
- **Um lugar por criatura.** Antes de procurar em um ponto, ela o reserva. A reserva cai quando ela muda de estado, é interrompida ou morre.
- **O coordenador só cuida de espaço.** Ele não sabe onde o jogador está.
- **Desviar umas das outras:** para até três, o desvio que já vem no movimento da Unreal (RVO) deve bastar. A conferir quando houver duas.

## Ritmo

A recomendação é **não fazer um diretor de tensão agora**. Em um prédio pequeno, a ronda já alterna pressão e alívio. Ele vira o extra M6 só se o teste mostrar tédio ou cansaço.

**Diagrama: diretor de tensão**

```mermaid
stateDiagram-v2
  state "Exploração" as Exploracao
  state "Aproximação" as Aproximacao
  [*] --> Exploracao
  Exploracao --> Aproximacao: 90 s sem sinal dela
  Exploracao --> Pico: começa uma caça
  Aproximacao --> Pico: começa uma caça
  Pico --> Descanso: a caça acabou há 5 s
  Descanso --> Exploracao: 30 a 45 s depois
```

| Estado | Efeito na escolha da próxima sala da ronda |
|---|---|
| Exploração | Nenhum |
| Aproximação | Salas perto da região do jogador valem o dobro |
| Pico | Nenhum. A caça segue as regras dela |
| Descanso | Salas perto da região do jogador valem metade |

- **A única saída dele é um peso por sala.** Assim ele não consegue dar posição, teleportar, fechar saídas nem mudar os sentidos dela.
- **Quatro estados no lugar de sete:** antecipação e acúmulo viraram aproximação; recuperação e alívio viraram descanso.
- **Regras, não nota:** com quatro estados, uma tabela é mais fácil de ajustar e de explicar.
- **Sem oscilar:** cada estado dura pelo menos 15 s, menos o pico.
- O intervalo de 30 a 45 s vem de Left 4 Dead. Alien: Isolation também separa quem conhece o mapa inteiro de quem caça. Fontes em [RESEARCH](RESEARCH.md).

## Sanidade

A recomendação é **deixar fora do TCC**. O ouvido é a habilidade principal do jogo, e sons falsos quebram a confiança nele.

Se a equipe retomar a ideia, quatro camadas ficam separadas:

| Camada | Exemplo | Quem escreve |
|---|---|---|
| 1. Mundo real | A porta bateu | Qualquer ação |
| 2. O que cada criatura sabe | "Algo bateu perto da recepção" | Só o sistema de som |
| 3. O que o protagonista percebe | "Ouvi passos" que não existem | Sanidade |
| 4. O que o jogador vê e ouve | Som no fone | Camadas 1 e 3 |

- A camada 3 nunca escreve na 1 nem na 2. Uma alucinação não atrai ninguém (T15).
- Se o jogador se assusta e corre, a corrida é real e vai para a camada 1.
- **Uma pista justa:** som real some na chuva; som falso não.
- **Acessibilidade:** opção para desligar os sons falsos sem perder história.

## Escritório mental

**Reconstituição** (extra M4) é a ponte mais barata entre criatura e investigação. O escritório mostra a planta do lugar, com alfinetes nos pontos em que ela ouviu algo.

- Os dados já existem: é o registro de depuração do M1, com outra roupa.
- Mostra **fatos**, como "02h14, corredor, algo bateu". A regra fica para o jogador concluir. Assim não vira enciclopédia.
- Ajuda quem perdeu a entender por quê, sem tutorial.

**Puzzles que usam o comportamento dela,** para o Luiz avaliar:

| Ideia | Regra usada | Por que não trava o jogo |
|---|---|---|
| Um bilhete traz os ramais do prédio. Ligar do orelhão para a sala certa tira a criatura do caminho | Toque alcança 30 m | Dá para passar sem ligar, com mais risco |
| A porta só abre por dentro, e quem abre é ela | Ela abre portas para investigar | Existe outro caminho, mais longo |
| A fechadura emperrada só pode ser forçada quando o trem passa | O trem é ruído de fundo | O trem sempre volta |
