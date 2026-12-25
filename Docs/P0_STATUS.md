# Fundação do gameplay: estado da rodada

Documento de retomada. Quem continuar o trabalho lê o [AGENTS](../AGENTS.md), este arquivo e o `git status`, e segue da [próxima ação](#próxima-ação). Atualizado a cada etapa.

## Estado atual

- **Branch:** `feat/p0-fundacao`, a partir da `main`. Só commits locais: sem push, merge ou tag.
- **Etapa em andamento:** M1, inventário e documentos.
- **O que muda para quem joga:** ainda nada. O código do inventário existe, mas as telas não foram montadas e nenhuma tecla o abre.

## Etapas

Uma etapa só é marcada quando compila, passa nos testes e foi olhada em imagem. "Jogado" fica para quem jogou de verdade.

| Etapa | Implementado | Compilado | Testado | Visto em imagem | Jogado |
|---|---|---|---|---|---|
| M0. Porta e objeto interativo fora de `Prototype/` | sim | sim | sim | não se aplica | não |
| M1. Inventário e documentos | parte: regras e código das telas | só o target Editor | não | não | não |
| M2. Inspeção 3D | não | não | não | não | não |
| M3. Interação | não | não | não | não | não |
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

## Decisões desta rodada

Vão para o [DECISIONS](DECISIONS.md) no fim, a partir da D-028.

- A rodada adianta as fases 2 e 4 do roadmap, a pedido do desenvolvedor.
- O que um item aceita (examinar, combinar, descartar) é calculado a partir da ficha dele. Não há uma lista de permissões para manter em dia.
- Os campos `CustomState`, `InteractionTags` e `AudioReferences` da diretriz ficaram de fora até algum item precisar. O save terá número de versão para recebê-los.
- Evidência é um documento do tipo anotação, criado por uma descoberta. Existe uma coleção só.
- A partida da criatura pergunta aos documentos do jogador se ele tem o papel. Antes ela guardava a resposta por conta própria.

## Problemas conhecidos

- **As partidas da criatura e do telefone não podem ser vencidas nesta branch.** O papel e o bilhete passaram a apontar para uma ficha (`Document`), e as fichas ainda não foram criadas nem ligadas nos dois mapas. A `main` não é afetada.
- Os testes não rodaram depois do M0, e o target Game não foi compilado.

## Pendências

- Nada desta rodada foi jogado por uma pessoa.

## Próxima ação

1. Criar as fichas do papel e do bilhete (`UTDGDocumentDefinition`) e ligá-las em `L_Prototype_Creature` e `L_Prototype_Phone`. Rodar a suíte e as partidas do robô com as mesmas sementes.
2. Gerar os Widget Blueprints em `Content/TDG/UI/`: `WBP_Inventory`, `WBP_Documents`, `WBP_Hud`, `WBP_Slot` e as linhas de texto. As classes-base estão em `Source/TerraDaGaroa/UI/` e dizem quais nomes cada tela precisa ter (`BindWidget`). As texturas saem de `Art/UI/make_ui.py`. Quem gera as telas é um código de editor descartável, fora do repositório.
3. Criar a ação de abrir o inventário (`Tab` e `I`), os sete itens provisórios e a receita da foto.
4. Escrever os testes do inventário, dos documentos e dos menus, e tirar as capturas em 720p, 1080p e 1440p.
