# Fundação do gameplay: estado da rodada

Documento de retomada. Quem continuar o trabalho lê o [AGENTS](../AGENTS.md), este arquivo e o `git status`, e segue da [próxima ação](#próxima-ação). Atualizado a cada etapa.

## Estado atual

- **Branch:** `feat/p0-fundacao`, a partir da `main`. Só commits locais: sem push, merge ou tag.
- **Etapa em andamento:** M4, vida e captura.
- **O que muda para quem joga:** `Tab` ou `I` abre o inventário em todos os mapas, com os documentos já lidos. Os sete itens provisórios existem, mas ainda não estão em nenhum mapa.

## Etapas

Uma etapa só é marcada quando compila, passa nos testes e foi olhada em imagem. "Jogado" fica para quem jogou de verdade.

| Etapa | Implementado | Compilado | Testado | Visto em imagem | Jogado |
|---|---|---|---|---|---|
| M0. Porta e objeto interativo fora de `Prototype/` | sim | sim | sim | não se aplica | não |
| M1. Inventário e documentos | sim | sim | sim | sim, em 720p, 1080p e 1440p | não |
| M2. Inspeção 3D | sim | sim | sim | sim, em 720p, 1080p e 1440p | não |
| M3. Interação | sim | sim | sim | não se aplica | não |
| M4. Vida, captura e recuperação | não | não | não | não | não |
| M5. Save e ponto de registro | não | não | não | não | não |
| M6. Puzzles | não | não | não | não | não |
| M7. Portas, chaves e trancas | não | não | não | não | não |
| M8. Mapa integrado | não | não | não | não | não |

## Última compilação e últimos testes

| O quê | Resultado | Quando |
|---|---|---|
| Testes automatizados antes da rodada | 110 de 110 | 25/12/2026 |
| Robô, 80 partidas com sementes fixas, antes da rodada | criatura 13 vitórias em 40; telefone 27 em 40 | 25/12/2026 |
| O mesmo depois do M0 | 110 de 110; as 80 partidas idênticas | 25/12/2026 |
| Suíte depois do M1 e do M2, com os dois targets compilados | 123 de 123 | 25/12/2026 |
| Robô depois do M1 e do M2 | as 80 partidas idênticas às de antes | 25/12/2026 |
| Telas com o mouse, com imagem | passou | 25/12/2026 |
| Suíte depois do M3, com os dois targets compilados | 126 de 126 | 25/12/2026 |
| Robô depois do M3 | as 80 partidas idênticas às de antes | 25/12/2026 |

## Decisões desta rodada

Vão para o [DECISIONS](DECISIONS.md) no fim, a partir da D-028.

- A rodada adianta as fases 2 e 4 do roadmap, a pedido do desenvolvedor.
- O que um item aceita (examinar, combinar, descartar) é calculado a partir da ficha dele. Não há uma lista de permissões para manter em dia.
- Os campos `CustomState`, `InteractionTags` e `AudioReferences` da diretriz ficaram de fora até algum item precisar. O save terá número de versão para recebê-los.
- Evidência é um documento do tipo anotação, criado por uma descoberta. Existe uma coleção só.
- A interação tem um canal de colisão próprio, `TDGInteraction`. Ele responde como o de visão em todos os perfis, e um teste confere isso e todos os mapas. `WeaponTrace`, `EnemySense` e `Interactable`, sugeridos na diretriz, não foram criados: nada hoje precisa que a arma ou a criatura vejam o cenário de outro jeito.
- Todo objeto interativo avisa o Blueprint quando ganha foco, começa, termina, recusa, recebe um item ou muda de estado. As regras do jogo não podem depender desses avisos.
- A partida da criatura pergunta aos documentos do jogador se ele tem o papel. Antes ela guardava a resposta por conta própria.

## Como as telas e os itens são refeitos

- **Telas** (`Content/TDG/UI/WBP_*`): abra no editor e mude o que quiser. As classes-base, em `Source/TerraDaGaroa/UI/`, dizem quais nomes cada tela precisa ter (`BindWidget`). As primeiras versões foram geradas por um código de editor descartável, fora do repositório.
- **Texturas da interface:** `Art/UI/make_ui.py`. **Sons:** `Art/UI/make_ui_sounds.py`.
- **Itens provisórios:** `Art/Foundation/make_items.py` desenha a textura e os modelos. O número no verso da foto é a constante `CODE`, e a gaveta do M6 usa o mesmo.

## Problemas conhecidos

- Nenhum aberto nas etapas prontas.

## Pendências

- Nada desta rodada foi jogado por uma pessoa.

## Próxima ação

M4: vida com cinco condições, curativo que cura, monitor no inventário e a consequência de ser pego fora dos mapas antigos (`Encounter/`).
