# Roadmap técnico

Sem datas: o quadro da equipe não tem prazos e a data de entrega do TCC ainda precisa ser informada. A ordem segue dependências reais.

```mermaid
flowchart LR
  F0[0 Base] --> F1[1 Câmera e movimento]
  F1 --> F2[2 Interação]
  F1 --> F2b[2b Teste de mira]
  F1 --> F3[3 Visual PSX]
  F2b --> G1{G1 Controle A ou B}
  F2 --> G2{G2 Mecânica central}
  G2 --> F4[4 Inventário e save]
  F2 --> F4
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

## Fase 0: Base

- **Objetivo:** projeto versionado, documentado, compilável e testável por script.
- **Entregáveis:** repositório local, scripts, documentação, mapa inicial e testes de fumaça.
- **Aceite:** compila, testa e abre por script, inclusive a partir de um clone limpo.
- **Riscos:** existir uma única cópia do projeto até o remoto ser criado.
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

> **Portão G2: mecânica central (D-011).** Validar um caso pequeno do escritório mental em papel ou greybox antes do inventário. É o maior risco do projeto.

## Fase 4: Inventário e save

- **Depende de:** Fase 2 e G2.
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
