# Fundação do gameplay: estado da rodada

Documento de retomada. Quem continuar o trabalho lê o [AGENTS](../AGENTS.md), este arquivo e o `git status`, e segue da [próxima ação](#próxima-ação).

## Estado atual

- **Branch:** `feat/p0-fundacao`, a partir da `main`, enviada ao GitHub em 26/12/2026. Ainda sem merge e sem tag.
- **Etapa em andamento:** nenhuma. As oito etapas estão implementadas, testadas, medidas e em um pacote, `Builds/TerraDaGaroa-v0.4.0.33-p0-foundation`. Falta alguém jogar.
- **O que muda para quem joga:** o mapa novo, `L_Prototype_Foundation`, tem começo, meio e fim. As regras estão em [GAMEPLAY_SYSTEMS](GAMEPLAY_SYSTEMS.md#fundação), e o roteiro da primeira partida, em [TESTING](TESTING.md#partida-na-fundação). Nos mapas antigos, `Tab` ou `I` abre o inventário, e ser pego continua terminando a partida.

## Etapas

Uma etapa só é marcada quando compila, passa nos testes e foi olhada em imagem. "Jogado" fica para quem jogou de verdade.

| Etapa | Implementado | Compilado | Testado | Visto em imagem | Jogado |
|---|---|---|---|---|---|
| M0. Porta e objeto interativo fora de `Prototype/` | sim | sim | sim | não se aplica | não |
| M1. Inventário e documentos | sim | sim | sim | sim, em 720p, 1080p e 1440p | não |
| M2. Inspeção 3D | sim | sim | sim | sim, em 720p, 1080p e 1440p | não |
| M3. Interação | sim | sim | sim | não se aplica | não |
| M4. Vida, captura e recuperação | sim | sim | sim | sim, em 720p, 1080p e 1440p | não |
| M5. Save e ponto de registro | sim | sim | sim | sim, em 720p, 1080p e 1440p | não |
| M6. Puzzles | sim | sim | sim | sim, em 720p, 1080p e 1440p | não |
| M7. Portas, chaves e trancas | sim | sim | sim | sim, em 1080p | não |
| M8. Mapa integrado | sim | sim | sim | sim, cômodos em 1080p e telas nas três | não |

## Última compilação e últimos testes

| O quê | Resultado | Quando |
|---|---|---|
| Antes da rodada | 110 testes, todos passaram. Robô nos mapas antigos: criatura 13 vitórias em 40, telefone 27 em 40 | 25/12/2026 |
| Suíte inteira, com os dois targets compilados | 148 de 148 | 26/12/2026 |
| As mesmas 80 partidas do robô nos mapas antigos | idênticas às de antes, em todas as etapas | 26/12/2026 |
| Robô jogando a demonstração inteira pelo teclado | termina sem ser pego, e também sendo pego, usando a gaze, caindo e voltando do registro | 26/12/2026 |
| Gravar em um processo, fechar e continuar em outro | tudo voltou: itens, foto combinada, pista, papel lido, vida, lanterna acesa, portas, trancas, cadeado e gaveta | 26/12/2026 |
| Dificuldade: 16 partidas de um robô que só se guia pelo som | 6 terminadas sem nenhum arranhão, de 81 a 106 s cada | 26/12/2026 |
| Clone limpo, com os dois targets compilados | 148 de 148 | 26/12/2026 |
| 21 regras quebradas de propósito: inventário, receita, save, ID, captura, trancas, puzzle e telas | todas acusadas. Duas só depois de melhorar o teste. Sem a conferência do save, um arquivo estragado derruba o jogo | 26/12/2026 |
| Dentro do pacote | o robô termina a demonstração dos dois jeitos, e gravar, fechar e continuar em outra abertura traz tudo de volta. As capturas dele mostraram dois defeitos das telas, já corrigidos | 26/12/2026 |
| Desempenho | GPU de 3,9 a 4,5 ms no mapa novo e até 7,8 ms com a inspeção girando, de um limite de 8. O mapa da criatura custa o mesmo de antes. Tabelas na [D-036](DECISIONS.md#d-036-cenário-provisório-de-caixas-vestidas) e na [D-029](DECISIONS.md#d-029-regras-em-c-e-telas-em-umg) | 26/12/2026 |

## Decisões desta rodada

Estão no [DECISIONS](DECISIONS.md), da D-028 à D-036.

## O que o save guarda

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
- **Mapa:** `L_Prototype_Foundation` foi montado por script e agora é editado no editor, como qualquer mapa. Um objeto novo ganha o próprio ID ao ser colocado.
- **Paredes, pisos, portas, placas e móveis:** `Art/Foundation/make_rooms.py` desenha as texturas, e os modelos estão em `Foundation_Rooms.blend`. As caixas das paredes usam o material `M_PSXWorld`.
- **Itens provisórios:** `Art/Foundation/make_items.py` desenha a textura e os modelos. O número no verso da foto é a constante `CODE`, e o cadeado da gaveta usa o mesmo: um teste reprova se eles se separarem.
- **Arquivo de aço e cadeado:** `Foundation_Props.blend`, com a textura de `Art/Foundation/make_props.py`.
- **Sons do relógio de ponto, da gaveta e das trancas:** `Art/Foundation/make_sounds.py`.

## Problemas conhecidos

- Nenhum defeito aberto.

## Pendências

- Nada desta rodada foi jogado por uma pessoa.
- O mapa novo só usa o controle relativo à câmera (B). A comparação com o tanque continua nos mapas de protótipo.
- Textos, objetos e sons são de teste, à espera do Luiz, do Thiago e do Felipe.

## Próxima ação

1. Jogar o pacote pelo [roteiro](TESTING.md#partida-na-fundação), primeiro sem consultar nada.
2. Corrigir o que a partida mostrar e só então integrar na `main`.
3. Quando a planta do Luiz chegar, montar a primeira fase com as peças de [GAMEPLAY_SYSTEMS](GAMEPLAY_SYSTEMS.md#montar-uma-fase-com-estas-peças).
