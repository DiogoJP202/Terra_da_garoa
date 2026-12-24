# Game Design

Fonte principal: quadro da equipe no [Trello](https://trello.com/b/9XwdkEsL/terra-da-garoa), lido em 23/12/2026. Se este documento e o quadro divergirem, vale o quadro até a equipe registrar a mudança em [DECISIONS.md](DECISIONS.md).

## Visão

Survival horror autoral em português, com estética inspirada nos jogos de PS1 e usabilidade moderna. O jogador explora, investiga e resolve puzzles sob tensão, com combate próximo e à distância contra monstros.

Referências de princípios, não de conteúdo: Resident Evil clássico, Silent Hill e jogos independentes de terror PSX. Personagens, cenários, interfaces e assets são próprios.

## Pilares iniciais

1. Exploração
2. Investigação
3. Puzzles
4. Tensão
5. Combate próximo e à distância

## Confirmado pela equipe

- Estética PS1 sem herdar todas as limitações do hardware da época.
- Experiência moderna de controle, usabilidade e acessibilidade.
- **Câmera fixa**, por zonas. O esquema de controle, tanque ou relativo à câmera, continua em avaliação.
- **Um único sistema de combate** para qualquer perspectiva de câmera.
- Primeiros protótipos na Unreal Engine.

## Hipóteses em avaliação

Nada nesta tabela é requisito.

| Hipótese | O que falta descobrir | Prioridade no quadro |
|---|---|---|
| Controles de tanque ou relativos à câmera | Desorientação nos cortes, conforto | P0 |
| Escritório mental e quadro de investigação | Fluxo de entrada e saída, conexão de pistas, consequências | P0 (design), P1 (protótipo) |
| Interação física nos puzzles | Quando ajuda a investigação e quando só soma cliques | P0 |
| Sanidade | Gatilhos, feedback e relação com o loop | P0, mas espera a mecânica central |
| Recarga interativa | Se diferencia o jogo ou quebra o ritmo | P1 |
| Ferimentos e cura contextual | Nível de complexidade aceitável | P1 |
| Dois finais | Custo e necessidade narrativa | P1 |
| Inimigo perseguidor | Se deve existir | P2 |

## Loop principal (hipótese)

Explorar → encontrar pista → interpretar → interagir ou resolver → avançar sob tensão.

**A mecânica central ainda não foi escolhida.** É a questão de design com mais dependências: inventário, sanidade e escritório mental esperam por ela.

## Escritório mental (proposta)

Espaço ligado à mente do protagonista para consultar evidências, revisar documentos, relacionar pistas e formular hipóteses. O funcionamento está sendo elaborado pelo game design. A única consequência técnica por enquanto é uma regra de arquitetura: evidência é dado e o progresso não fica preso ao personagem nem ao mapa.

## O que a programação precisa receber

| Entrega | Libera |
|---|---|
| Um puzzle inicial descrito: contexto, pistas, regra, resolução, feedback e casos de erro | Fase 2 |
| Um caso pequeno completo do escritório mental | Portão G2 |
| Planta baixa da primeira fase, com dimensões aproximadas | Blockout e vertical slice |
| Demo de referência citada na ata, com 2 ou 3 aprendizados | Avaliação da interação |

## Divergências entre briefing técnico e quadro

- O quadro exige que a perspectiva seja escolhida comparando também **combate**. A câmera fixa foi confirmada em 23/12/2026, com o teste de mira pronto, mas antes do playtest ([D-010](DECISIONS.md)). O cartão do quadro ainda precisa refletir isso.
- "Papel da sanidade" está como P0, mas o próprio cartão espera a mecânica central. Sugestão à equipe: rebaixar para P1.
- O quadro não tem cartões para repositório, builds e ambiente.
