# Fundação do gameplay: estado da rodada

Documento de retomada. Quem continuar o trabalho lê o [AGENTS](../AGENTS.md), este arquivo e o `git status`, e segue da [próxima ação](#próxima-ação). Atualizado a cada etapa.

## Estado atual

- **Branch:** `feat/p0-fundacao`, a partir da `main`. Só commits locais: sem push, merge ou tag.
- **Etapa em andamento:** M8, mapa integrado.
- **O que muda para quem joga:** o mapa novo, `L_Prototype_Foundation`, abre na tela de início e já tem os sete itens, os três papéis, a criatura, a chuva, o relógio de ponto e o cadeado. O número no verso da foto abre a gaveta do escritório, onde está a chave do arquivo. A porta do arquivo está trancada, e a saída dele para a rua tem um trinco que só se puxa por dentro. Ainda é de caixas cinza e não tem final. Nos mapas antigos, `Tab` ou `I` abre o inventário, e ser pego continua terminando a partida.

## Etapas

Uma etapa só é marcada quando compila, passa nos testes e foi olhada em imagem. "Jogado" fica para quem jogou de verdade.

| Etapa | Implementado | Compilado | Testado | Visto em imagem | Jogado |
|---|---|---|---|---|---|
| M0. Porta e objeto interativo fora de `Prototype/` | sim | sim | sim | não se aplica | não |
| M1. Inventário e documentos | sim | sim | sim | sim, em 720p, 1080p e 1440p | não |
| M2. Inspeção 3D | sim | sim | sim | sim, em 720p, 1080p e 1440p | não |
| M3. Interação | sim | sim | sim | não se aplica | não |
| M4. Vida, captura e recuperação | sim | sim | sim | sim, em 720p, 1080p e 1440p | não |
| M5. Save e ponto de registro | sim | sim | sim | sim, em 720p e 1080p | não |
| M6. Puzzles | sim | sim | sim | sim, em 720p e 1080p | não |
| M7. Portas, chaves e trancas | sim | sim | sim | sim, em 1080p | não |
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
| Suíte depois do M4, com os dois targets compilados | 131 de 131 | 25/12/2026 |
| Robô depois do M4 | as 80 partidas idênticas às de antes | 25/12/2026 |
| Gravar em um processo, fechar e continuar em outro | item, foto combinada, pista, papel lido, vida, lanterna acesa e porta aberta voltaram | 25/12/2026 |
| Suíte depois do M5, com os dois targets compilados | 136 de 136 | 25/12/2026 |
| Robô depois do M5 | as 80 partidas idênticas às de antes | 25/12/2026 |
| Suíte depois do M6, com os dois targets compilados | 141 de 141 | 25/12/2026 |
| Gravar em um processo e continuar em outro, com o cadeado resolvido e a gaveta aberta | tudo voltou | 25/12/2026 |
| Robô depois do M6 | as 80 partidas idênticas às de antes | 25/12/2026 |
| Suíte depois do M7, com os dois targets compilados | 144 de 144 | 26/12/2026 |
| Gravar em um processo e continuar em outro, com o arquivo destrancado e a saída ainda no trinco | tudo voltou | 26/12/2026 |
| Robô depois do M7 | as 80 partidas idênticas às de antes | 26/12/2026 |

## Decisões desta rodada

Vão para o [DECISIONS](DECISIONS.md) no fim, a partir da D-028.

- A rodada adianta as fases 2 e 4 do roadmap, a pedido do desenvolvedor.
- O que um item aceita (examinar, combinar, descartar) é calculado a partir da ficha dele. Não há uma lista de permissões para manter em dia.
- Os campos `CustomState`, `InteractionTags` e `AudioReferences` da diretriz ficaram de fora até algum item precisar. O save terá número de versão para recebê-los.
- Evidência é um documento do tipo anotação, criado por uma descoberta. Existe uma coleção só.
- A interação tem um canal de colisão próprio, `TDGInteraction`. Ele responde como o de visão em todos os perfis, e um teste confere isso e todos os mapas. `WeaponTrace`, `EnemySense` e `Interactable`, sugeridos na diretriz, não foram criados: nada hoje precisa que a arma ou a criatura vejam o cenário de outro jeito.
- Todo objeto interativo avisa o Blueprint quando ganha foco, começa, termina, recusa, recebe um item ou muda de estado. As regras do jogo não podem depender desses avisos.
- A partida da criatura pergunta aos documentos do jogador se ele tem o papel. Antes ela guardava a resposta por conta própria.
- A criatura só ganhou a ordem de soltar. Quanto custa ser pego e o que vem depois ficam em `ATDGEncounter`, o único que conhece ela e a vida, com os números em um Data Asset (`DA_Capture`: 40 de dano, 1,2 s presa, 3 s de folga). Mapas sem ele, como os dois protótipos, continuam com a regra antiga.
- Quem foi solto ganha a folga porque ela fica parada, atravessável e sem memória. Percepção e velocidade não mudaram.
- O curativo confere antes de ser gasto: sem ferimento, recusa e continua no inventário.
- O save alterna dois arquivos (`Saved/SaveGames/TerraDaGaroa_A.sav` e `_B.sav`), cada um com número de ordem e soma de conferência. Vale o mais novo que estiver inteiro. Uma gravação que falha nunca toca no anterior.
- Carregar sempre reabre o mapa e só depois aplica o estado. Assim criatura, relógios e ouvintes nascem de novo, sem sobras.
- Cada objeto do mapa tem um ID gravado nele (`UTDGPersistentComponent`), criado ao pôr o objeto pelo editor e refeito ao copiá-lo. Um teste reprova ID repetido, ou vazio em um mapa com ponto de registro.
- Não dá para registrar durante a caçada, preso pela criatura, caindo, saindo do mapa ou sem espaço livre no ponto de volta.

- Um puzzle é um componente só, `UTDGPuzzleComponent`, que recebe a resposta inteira de uma vez. Quem a recolhe é outro: a tela do cadeado, ou o disco do telefone. Ele não sabe de interface.
- O que um puzzle solta segue o contrato `ITDGReleasable`, que tem uma função só. Fechaduras o cumprem hoje. O puzzle guarda se foi resolvido, e soltar de novo ao carregar não repete som, aviso nem entrega.
- A tranca (`UTDGLockComponent`) é separada de estar aberto ou fechado, e é a mesma para gaveta e porta. Ela diz por que não abre. Uma chave só some se a tranca mandar, e um teste reprova um mapa em que uma chave some na primeira de duas fechaduras.
- Saber o número basta para abrir o cadeado, mesmo sem ter achado a foto, como já acontece com o ramal do telefone: a investigação vira conhecimento de quem joga.
- O arquivo de aço fica de lado para a câmera. De frente, o corpo de quem abre escondia a gaveta.
- Uma porta trancada conta como passagem que não se atravessa, igual a uma janela. A criatura já sabia o que fazer nesse caso: vai até perto, escuta e volta. O som passa como em uma porta fechada qualquer.
- A tranca também corta a rota na navegação, e soltar a tranca devolve a rota. Isso só funciona se a navegação do mapa aceitar mudanças com o jogo rodando (`Runtime Generation` em `Dynamic Modifiers Only`). Um teste reprova um mapa com porta trancada que esqueça isso. Os mapas antigos não mudaram.
- O primeiro `E` destranca e o segundo abre. O texto da porta só vira "Examinar porta" depois que o jogador tentou abrir: antes disso, ele não tem como saber.
- A chave errada só é testada pelo inventário. Com `E`, a porta usa a chave certa, se houver, ou diz que está trancada.

### O que o save guarda

| Fica | Volta ao começo a cada chegada |
|---|---|
| Vida, inventário, item na mão, documentos e quais foram lidos | Posição, memória e estado da criatura |
| Objetos pegos, portas e gavetas abertas, trancas e puzzles, até os só tentados | Ruídos, chuva, TV, rádio e telefonemas |
| Progresso por nome e o estado dos outros mapas visitados | Mola das portas, luzes, relógios e avisos na tela |

- **Voltar ao último registro:** é o que acontece ao cair sem vida, ou pela pausa. Perde o que veio depois do registro.
- **Começar de novo:** volta ao primeiro mapa da partida, sem nada. O registro em disco só é trocado quando o jogador bate o ponto outra vez.
- **Ir a outro mapa** (`UTDGSaveSubsystem::Travel`): leva tudo e guarda o estado do mapa que ficou para trás. Ainda não há um segundo mapa para usar isso.

## Como as telas e os itens são refeitos

- **Telas** (`Content/TDG/UI/WBP_*`): abra no editor e mude o que quiser. As classes-base, em `Source/TerraDaGaroa/UI/`, dizem quais nomes cada tela precisa ter (`BindWidget`). As primeiras versões foram geradas por um código de editor descartável, fora do repositório.
- **Texturas da interface:** `Art/UI/make_ui.py`. **Sons:** `Art/UI/make_ui_sounds.py`.
- **Sons do relógio de ponto, da gaveta e das trancas:** `Art/Foundation/make_sounds.py`.
- **Arquivo de aço e cadeado:** modelos em `Art/Foundation/Foundation_Props.blend`, com a textura de `Art/Foundation/make_props.py`.
- **Mapa:** `L_Prototype_Foundation` foi montado por script e agora é editado no editor, como qualquer mapa. Um objeto novo ganha o próprio ID ao ser colocado.
- **Itens provisórios:** `Art/Foundation/make_items.py` desenha a textura e os modelos. O número no verso da foto é a constante `CODE`, e o cadeado da gaveta usa o mesmo: um teste reprova se eles se separarem.

## Problemas conhecidos

- Nenhum aberto nas etapas prontas.

## Pendências

- Nada desta rodada foi jogado por uma pessoa.

## Próxima ação

M8, nesta ordem:

1. Objetivo e final: `ATDGGoal` no mapa, a tela de fim e a volta à tela de início.
2. Telefone no prédio e na rua, para atrair a criatura.
3. Arte provisória no lugar das caixas cinza: paredes, pisos, portas, placas e móveis (`Art/Foundation/make_rooms.py`).
4. Robô jogando os 18 passos da diretriz pelo teclado, uma vez sem ser pego e outra sendo pego e voltando do registro.
5. As 15 imagens pedidas, a suíte inteira, o robô dos mapas antigos e a medição de desempenho.
