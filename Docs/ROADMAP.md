# Roadmap técnico

**Prazo do TCC:** até 3 meses, informado em 24/12/2026. Falta a data exata, e o quadro da equipe não tem prazos. A ordem segue dependências reais.

```mermaid
flowchart LR
  F0[0 Base] --> F1[1 Câmera e movimento]
  F1 --> F2[2 Interação]
  F1 --> F2b[2b Teste de mira]
  F1 --> F2c[2c Protótipo do Ouvinte]
  F1 --> F3[3 Visual PSX]
  F2b --> G1{G1 Controle A ou B}
  F2 --> G2{G2 Mecânica central}
  F2c --> G2
  F2c --> F2d[2d Telefone]
  F2d --> G2
  F2c --> F6
  F2 --> F4[4 Inventário e save]
  G1 --> F5[5 Combate]
  F4 --> F5 --> F6[6 Inimigo comum]
  F4 --> F7[7 Investigação]
  G2 --> F7
  F7 --> F8[8 Sanidade]
  F3 --> F9[9 Vertical slice]
  F6 --> F9
  F7 --> F9
  F9 --> F10[10 Playtests e distribuição]
```

**Mudanças em relação à sequência inicial:** o visual PSX corre em paralelo às fases 1 e 2, porque a arte já está começando; surgem dois portões de decisão, G1 e G2; save entra junto do inventário; áudio vira trilha contínua a partir da Fase 3.

**Mudança de 25/12/2026:** as fases 2 e 4 foram adiantadas e feitas juntas, sem esperar o portão G2 nem a planta ([D-028](DECISIONS.md#d-028-a-fundação-antes-da-mecânica-central)). O estado está em [P0_STATUS](P0_STATUS.md).

## Proposta de corte para o prazo

> Proposta de 24/12/2026, aguardando a equipe. Enquanto ela não decidir, valem as fases descritas abaixo.

Três meses não comportam todas as fases como estão. A sugestão é entregar um prédio, uma criatura e de 10 a 15 minutos de jogo.

| Fase | Sugestão |
|---|---|
| 2 Interação | Fica: porta, documento, telefone e um puzzle. **Feita na fundação** |
| 4 Inventário e save | Encolhe: itens-chave sem grade e um ponto seguro. **Feita na fundação,** com 8 espaços |
| 5 Combate | Encolhe: a arma atual atordoa e faz barulho |
| 6 Inimigo comum | Vira o Ouvinte, começando pela Fase 2c |
| 7 Escritório mental | Encolhe para uma cena, e só se couber |
| 8 Sanidade | Sai do TCC |

Detalhes, ordem de corte e riscos em [AI/MILESTONES](AI/MILESTONES.md).

## Fase 0: Base

- **Objetivo:** projeto versionado, documentado, compilável e testável por script.
- **Entregáveis:** repositório local, scripts, documentação, mapa inicial e testes de fumaça.
- **Aceite:** compila, testa e abre por script, inclusive a partir de um clone limpo.
- **Riscos:** existir uma única cópia do projeto. Resolvido em 25/12/2026, com o remoto da [D-026](DECISIONS.md#d-026-repositório-público-no-github).
- **Não implementar:** gameplay.

## Fase 1: Câmera e movimentação

> Implementada, aguardando playtest. Pendência: suporte a controle, que ficou para depois da escolha entre A e B.

- **Objetivo:** comparar as opções A, B e C e escolher o renderer. A opção C, terceira pessoa, foi descartada depois ([D-010](DECISIONS.md)).
- **Depende de:** Fase 0.
- **Entregáveis:** `L_Prototype_Camera`, personagem placeholder, câmera por zonas, interação de teste, medição de renderer e primeiro pacote Development.
- **Aceite:** critérios em [GAMEPLAY_SYSTEMS.md](GAMEPLAY_SYSTEMS.md#fase-1-movimentação-câmera-e-interação-de-teste).
- **Riscos:** desorientação nos cortes; tempo gasto refinando uma opção que será descartada.
- **Decisões:** renderer (D-006) e recomendação provisória de perspectiva.
- **Não implementar:** inventário, combate, arte final.

## Fase 2: Interação

> **Implementada em 26/12/2026,** com um puzzle de teste no lugar do que virá do game design. Aguarda a primeira partida. Interruptor de luz, objeto que se arrasta e outros tipos de puzzle não foram feitos.

- **Objetivo:** base única para examinar, coletar e acionar puzzles.
- **Depende de:** Fase 1 e um puzzle especificado pelo game design.
- **Entregáveis:** interação reutilizável, um puzzle completo e IDs estáveis nos objetos.
- **Aceite:** o puzzle é resolvido do início ao fim, com feedback e casos de erro.
- **Riscos:** interação física virar cliques sem função.
- **Decisões:** quanto de manipulação direta o jogo terá.
- **Não implementar:** inventário completo.

## Fase 2b: Teste de mira

- **Objetivo:** dar base para escolher a perspectiva. Com a câmera fixa confirmada, falta escolher o controle.
- **Depende de:** Fase 1.
- **Entregáveis:** alvos parados, um alvo que avança, um disparo e um golpe de faca nas câmeras candidatas. O alvo que avança não estava na proposta inicial e entrou para testar mira sob pressão ([D-015](DECISIONS.md)). Depois do primeiro teste interno entraram a mira pelo corpo, a cabeça e a facada forte ([D-016](DECISIONS.md)).
- **Aceite:** playtest com pessoas de fora do desenvolvimento, registrado.
- **Não implementar:** munição, recarga, dano ao jogador, inimigos com IA, animação final.
- **Situação:** implementada, aguardando playtest.

> **Portão G1: esquema de controle, A ou B (D-010).** A câmera já está decidida: fixa. Sem o controle o combate não começa.

## Fase 2c: Protótipo do Ouvinte

> **Implementada em 24/12/2026,** no seco e na chuva forte. Aguarda o teste com cinco pessoas de fora, que decide se a ideia continua ([D-021](DECISIONS.md#d-021-protótipo-da-criatura-antes-de-inventário-e-combate)). O roteiro está em [TESTING](TESTING.md#teste-da-criatura).

- **Objetivo:** descobrir se o jogador entende que o barulho da cidade o esconde e usa isso de propósito.
- **Depende de:** Fase 1. Não espera o puzzle nem a escolha do controle.
- **Entregáveis:** cinco ambientes em caixas cinza, uma criatura cega que caça pelo som, tempo seco e chuva forte, sons provisórios, painel de depuração e pacote.
- **Aceite:** testes automatizados do M1 e teste com 5 pessoas de fora, em [AI/PROTOTYPE](AI/PROTOTYPE.md#teste-com-jogadores).
- **Riscos:** o jogador não perceber a regra; primeira vez com navegação, IA e áudio neste projeto.
- **Decisões:** se o barulho da cidade é a mecânica central (D-011).
- **Não implementar:** visão, combate, animação, telefone, inventário e arte final.

## Fase 2d: Telefone

> **Implementada e aceita em 25/12/2026:** depois da partida do desenvolvedor, o telefone fica no jogo. É a primeira parte do M2 e não esperou o teste com cinco pessoas ([D-025](DECISIONS.md#d-025-o-telefone-antes-do-teste-do-m1)). As perguntas para quem jogar estão em [TESTING](TESTING.md#partida-com-o-telefone).

- **Objetivo:** descobrir se mandar a criatura para outro lugar, à distância, é divertido.
- **Depende de:** Fase 2c.
- **Entregáveis:** mapa `L_Prototype_Phone`, orelhão com telefone de disco e a mão do personagem, aparelhos na recepção e no serviço, bilhete com os ramais e pacote.
- **Aceite:** T19 e T35, em [AI/TESTS](AI/TESTS.md), e uma partida do desenvolvedor.
- **Riscos:** ficar fácil demais para quem já sabe o ramal; discar cansar.
- **Decisões:** em que época a história se passa.
- **Não implementar:** chuva que acaba, trem, poça, pisos e memória de portas.

## Fase 3: Visual PSX (paralela às fases 1 e 2)

- **Objetivo:** regras visuais reproduzíveis.
- **Depende de:** renderer escolhido na Fase 1. Modelagem de props genéricos pode começar antes.
- **Entregáveis:** cena de referência, pós-processamento configurável, e regras em [ART_PIPELINE.md](ART_PIPELINE.md).
- **Estado:** implementado na rua de teste ([D-017](DECISIONS.md)), aguardando aprovação da equipe.
- **Fora:** áudio. Ainda não há sons nem direção sonora; entra quando houver uma proposta da equipe, no máximo no vertical slice.
- **Aceite:** cena aprovada pela equipe e dentro da meta de desempenho.
- **Riscos:** ilegibilidade no escuro; efeitos que cansam a vista.
- **Decisões:** resolução interna, paleta e texel density.
- **Não implementar:** produção em massa de cenários.

> **Portão G2: mecânica central (D-011).** Validar um caso pequeno do escritório mental em papel ou greybox. É o maior risco do projeto. O inventário já não espera por ele: os documentos e as anotações ficam em uma coleção que o escritório pode ler. O teste da Fase 2c também informa esta decisão.

## Fase 4: Inventário e save

> **Implementada em 26/12/2026,** junto com vida, documentos e inspeção. Aguarda a primeira partida. A volta entre mapas foi testada, mas o jogo ainda só tem um mapa com save.

- **Depende de:** Fase 2.
- **Entregáveis:** adquirir, consultar e usar um item; estado persistente entre mapas e sessões.
- **Aceite:** item e porta mantêm o estado após salvar e carregar.
- **Riscos:** complexidade antes das decisões de cura e recarga.
- **Não implementar:** crafting, gestão clínica de ferimentos.

## Fase 5: Combate

- **Depende de:** G1 e Fase 4.
- **Entregáveis:** arma à distância e corpo a corpo com regras compartilhadas.
- **Aceite:** um encontro completo, sem lógica duplicada por câmera.
- **Decisões:** recarga interativa: aprovar, simplificar ou descartar.
- **Não implementar:** arsenal variado.

## Fase 6: Inimigo comum

- **Depende de:** Fase 5.
- **Entregáveis:** percepção, aproximação, ataque, recuperação e reação.
- **Aceite:** comportamento legível, com espaço de fuga.
- **Riscos:** custo de animação e navegação em espaços apertados.
- **Não implementar:** perseguidor.

## Fase 7: Investigação e escritório mental

- **Depende de:** G2 e Fase 4.
- **Entregáveis:** entrada, saída e um caso completo.
- **Aceite:** uma pessoa de fora resolve o caso sem ajuda.
- **Riscos:** escopo narrativo.
- **Não implementar:** vários casos simultâneos.

## Fase 8: Sanidade e ramificação (se aprovadas)

- **Depende de:** Fase 7 e decisão da equipe.
- **Aceite:** uma consequência reproduzível, com feedback compreensível.
- **Decisões:** existência de dois finais.
- **Não implementar:** ramificação ampla.

## Fase 9: Vertical slice

- **Depende de:** fases 3, 6 e 7, planta baixa e blockout.
- **Entregáveis:** primeira fase com exploração, investigação, um puzzle, um encontro e áudio.
- **Aceite:** build jogável do início ao fim, com limitações documentadas.
- **Não implementar:** sistemas ainda não validados.

## Fase 10: Playtests, otimização e distribuição

- **Depende de:** Fase 9.
- **Entregáveis:** relatório de playtest, correções, pacote Shipping e página de distribuição.
- **Aceite:** meta de desempenho atingida na máquina de referência.
- **Não implementar:** conteúdo novo.
