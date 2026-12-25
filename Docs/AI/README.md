# IA dos inimigos

> **A primeira criatura já caça no protótipo,** no seco e na chuva forte. Falta o teste com cinco pessoas, que decide se a ideia continua. O resto é planejamento. O que funciona está em [GAMEPLAY_SYSTEMS](../GAMEPLAY_SYSTEMS.md).

**A ideia em uma frase:** você não se esconde atrás de móveis, você se esconde dentro do barulho da cidade.

## Por onde começar

| Se você é | Leia |
|---|---|
| Luiz | [CREATURES](CREATURES.md) e [PROTOTYPE](PROTOTYPE.md) |
| Felipe | [SOUND](SOUND.md) e a sua parte em [TEAM](TEAM.md) |
| Thiago | "Aparência e som" em [CREATURES](CREATURES.md#aparência-e-som) e a sua parte em [TEAM](TEAM.md) |
| Diogo | [ARCHITECTURE](ARCHITECTURE.md), [STUDY](STUDY.md) e [TESTS](TESTS.md) |
| Da banca | [AUDIT](AUDIT.md), [RESEARCH](RESEARCH.md) e [MILESTONES](MILESTONES.md) |

| Documento | Conteúdo |
|---|---|
| [AUDIT](AUDIT.md) | O que existia antes da criatura, com a prova de cada item |
| [RESEARCH](RESEARCH.md) | Referências por força da fonte, correções e o que não foi verificado |
| [SOUND](SOUND.md) | A regra do som, salas, portas e clima |
| [ARCHITECTURE](ARCHITECTURE.md) | Peças, memória, decisão, tecnologias, desempenho e depuração |
| [CREATURES](CREATURES.md) | O Ouvinte, outras nove criaturas, comunicação, ritmo e sanidade |
| [PROTOTYPE](PROTOTYPE.md) | Versões mínima e expandida, teste com jogadores, simulação e resultados do robô |
| [TESTS](TESTS.md) | T01 a T39 |
| [MILESTONES](MILESTONES.md) | Etapas, prioridades, cortes e riscos |
| [TEAM](TEAM.md) | Pedidos por pessoa e cartões para o Trello |
| [STUDY](STUDY.md) | Decisões explicadas e trilha de estudos |

A ordem do jogo inteiro fica em [ROADMAP](../ROADMAP.md), e as decisões em [DECISIONS](../DECISIONS.md), de D-018 a D-023. Para ler o código da criatura em ordem, use o [CODE_GUIDE](../CODE_GUIDE.md#9-som).

## Síntese

Escrita em 24/12/2026, antes do código. Os itens que o M1 mudou já estão corrigidos.

1. **Diagnóstico.** A base é boa: sistemas pequenos, separados e testados. Faltava o que a IA mais usa: som, animação, navegação e vida do jogador. O M1 trouxe som e navegação.
2. **O que a pesquisa ensinou.** O som deve seguir portas. Notar portas alteradas rende muito por pouco. O que o jogador não percebe não existe. Poucos estados bastam.
3. **Arquitetura.** Um sistema de som com salas e aberturas entrega indícios anônimos a cada criatura. Ela lembra, escolhe e age com cinco estados. São 15 peças no lugar de 23.
4. **Tecnologias.** Usar AIController, NavMesh, Data Assets e um subsistema. Adiar StateTree e EQS. Descartar audição nativa, Smart Objects, Behavior Tree, Mass, aprendizado de máquina e LLM.
5. **Diagrama geral.** Está no começo de [ARCHITECTURE](ARCHITECTURE.md#visão-geral).
6. **Essencial.** Som por salas, chuva como cobertura, o Ouvinte, o jogador ouvindo pela mesma conta e o painel que explica cada decisão.
7. **Adiado.** Visão, Zelador, diretor de tensão, perseguidor, esquadrão, sanidade e Imitador. Motivos em [MILESTONES](MILESTONES.md#o-que-não-devemos-implementar-agora).
8. **Roadmap.** M1, teste com 5 jogadores, M2, M3, no máximo um extra por vez e M7. Nenhum sistema novo no último terço do prazo.
9. **Estimativas.** De 7,5 a 14 h de implementação comigo para M1, M2, M3 e M7. Não inclui a sua leitura, arte, som, design, partidas de teste nem as fases 2 e 4. É isso que ocupa os 3 meses.
10. **Riscos técnicos.** Criatura presa em porta, som diferente entre jogador e criatura, primeiro personagem animado e primeiro áudio chegando juntos no M3.
11. **Dependências da equipe.** Planta em volta e puzzle do Luiz, sons do Felipe, personagem de teste do Thiago. Nada disso trava o M1.
12. **Primeiro protótipo.** Cinco ambientes em caixas cinza, uma criatura cega, seco e chuva forte. Pegar um documento e sair.
13. **Documentos.** Os onze desta pasta, mais seis decisões e a mudança no roadmap.
14. **Decisões que faltam.** Lista abaixo.
15. **Primeira etapa de implementação.** As regras puras do som, com testes, antes de qualquer mapa.
16. **Perguntas necessárias.** Só duas, e nenhuma trava o M1: a data exata da entrega e o que a banca exige.

**Decisões que faltam**

| Decisão | Recomendação | Quem |
|---|---|---|
| A criatura morre? | Só atordoa: mantém a ameaça e evita balancear vida e munição | Luiz e equipe |
| O que acontece ao ser pego? | Volta ao último ponto seguro | Luiz |
| O barulho da cidade é a mecânica central (D-011)? | Decidir depois do teste | Equipe |
| Controle A ou B no teste? | B, para não medir duas coisas ao mesmo tempo | Diogo |
| A porta da rua se fecha sozinha? | Sim, antes do teste: abrir a janela na chuva passa a ser uma escolha que faz diferença. Os números estão em [PROTOTYPE](PROTOTYPE.md#jogador-robô-no-mapa-de-verdade) | Diogo |
| Legendas de som são requisito? | Sim: sem elas, quem não ouve bem não joga | Equipe |
| O corte das fases 4, 5, 7 e 8? | Aceitar, para caber no prazo | Equipe |

## As 20 perguntas

**1. Qual deve ser o verdadeiro diferencial da nossa IA?**
Uma cidade que participa do ouvido da criatura, com uma regra que o jogador aprende e usa. Não é a complexidade da IA.

**2. Qual é o melhor modelo de tomada de decisão para nosso escopo?**
Poucos estados explícitos em C++, com uma nota só para escolher qual indício seguir.

**3. StateTree + Utility AI é realmente a melhor escolha?**
Para várias criaturas, é uma boa escolha. Para a primeira, é cedo: custa dois plugins e um asset binário para organizar cinco estados. Os gatilhos para trocar estão em [ARCHITECTURE](ARCHITECTURE.md#comparação-dos-modelos).

**4. Precisamos desenvolver um sistema de audição próprio?**
Sim. O da Unreal mede em linha reta, ignora paredes e entrega quem fez o som.

**5. Como implementar chuva afetando som e visão de maneira eficiente e compreensível?**
No som, a chuva é um ruído de fundo por sala, que entra pelas aberturas. A conta é a mesma dos passos, feita a cada ruído. Na visão, no futuro, um limite de distância que vale só ao ar livre.

**6. Como permitir que criaturas investiguem sem saber a localização real do jogador?**
Elas recebem só um lugar aproximado, a incerteza, a hora e a força. O autor do ruído não sai do sistema de som, e um teste confere isso.

**7. Como construir memória ambiental sem comprometer performance?**
Cada criatura lembra só do que ela mesma tocou, começando pelas portas, e compara ao passar. Não há varredura do cenário.

**8. Como realizar comunicação sem criar consciência coletiva?**
O chamado é um som comum. Passa pelas portas, some na chuva, chega com metade da força, diz onde está quem chamou e não é repassado.

**9. Como tornar as criaturas imprevisíveis, mas justas?**
Rota e pausas variam. Regras e avisos, nunca.

**10. Como elas podem interagir com o cenário sem aumentar excessivamente o trabalho de animação?**
Um gesto só, para portas. O resto é som, luz e pausa.

**11. Como utilizar o Level Design para aumentar a sensação de inteligência?**
Salas que formam uma volta, duas saídas em cada uma, barulho longe do caminho e janela no ponto de passagem.

**12. Como criar comportamentos emergentes utilizando poucos sistemas fundamentais?**
Com três que se cruzam: ruído, aberturas e indícios. Uma porta aberta muda o caminho do som, e a criatura vai ao lugar errado sem ninguém ter programado isso.

**13. Como diferentes criaturas podem reutilizar o mesmo código?**
Uma classe e um Data Asset por criatura: sentidos, velocidades e como ela reage a cada tipo de som.

**14. Como integrar sanidade, investigação e criaturas?**
Investigar revela ferramentas, como horários e números de telefone. O escritório mental mostra o que a criatura ouviu. A sanidade sai do TCC, e se voltar, uma alucinação nunca gera ruído real.

**15. É interessante possuir um perseguidor persistente?**
Não agora. O Ouvinte, em um prédio pequeno, já cumpre esse papel.

**16. O que devemos implementar primeiro?**
O M1, começando pelas regras do som.

**17. O que devemos evitar completamente nesta etapa?**
Visão, diretor de tensão, esquadrão, plugins de IA e aprendizado de máquina.

**18. Qual seria o menor protótipo capaz de provar que nossa proposta funciona?**
Cinco ambientes, uma criatura e duas condições de chuva.

**19. Como medir se o jogador realmente percebe a inteligência dos inimigos?**
Perguntar "por que ela foi até você?" e comparar a resposta com o registro da partida.

**20. Qual seria uma proposta ainda mais interessante e original que as ideias já apresentadas?**
**O telefone é uma arma.** Descobrir um número na investigação permite ligar do orelhão e atrair a criatura para longe. Fora do gancho, o telefone une duas salas pelo som: você ouve o que acontece lá, e ela ouve você.

## Onde este plano pode estar errado

- **Salas e aberturas servem para interiores.** Na rua, o som anda em linha reta. Uma cidade aberta pediria outra solução.
- **A simulação usa um jogador robô.** Ela mostra que as regras separam quem joga bem de quem joga mal, não que o jogo diverte.
- **O M3 é o elo mais fraco.** Junta o primeiro personagem animado, o primeiro áudio e a primeira planta real.
- **Todos os números são chutes informados.** O teste com pessoas é que decide.
- **Depender do som exclui jogadores.** As legendas entram no M3 como requisito proposto.

## Palavras usadas

| Palavra | Significado |
|---|---|
| Ruído | Um som que o jogo considera, com lugar e alcance em metros |
| Margem | O quanto o ruído venceu a distância, as portas e o fundo |
| Fundo | Barulho contínuo que cobre os outros: chuva, TV, trem |
| Abertura | Porta, janela, escada ou linha telefônica entre duas salas |
| Indício | O que a criatura sabe sobre um ruído. Diferente de pista, que é da investigação do jogador |
