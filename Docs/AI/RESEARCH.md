# Pesquisa

Lida em 24/12/2026. As referências estão separadas pela força da fonte, porque muita coisa que se repete sobre IA de jogos vem de análise externa, não de quem fez.

**Custo de adaptar ao nosso projeto:** baixo, já cabe no M1 ou M2; médio, algumas horas a mais; alto, um sistema próprio.

Para o texto do TCC, os dados de autor, ano, título e link estão aqui, mas ainda não no formato ABNT.

## O que muda no nosso projeto

1. **Som por salas e portas.** Thief e Splinter Cell: Blacklist chegaram à mesma solução, em artigos de 1999 e 2015.
2. **Porta alterada é o melhor negócio.** Blacklist aponta a percepção de mudanças no ambiente como o maior retorno pelo esforço.
3. **Se o jogador não percebe, não existe.** Dois estúdios cortaram ou refizeram sistemas por esse motivo.
4. **Tipo de inimigo é dado.** Os infectados de The Last of Us usam uma classe só.
5. **Poucos estados.** F.E.A.R. ficou famoso com três.
6. **Ritmo é regra simples.** Left 4 Dead usa uma medida grosseira de intensidade, e basta.

## Fontes de quem desenvolveu, lidas

| Referência | Problema que resolve e como | No Terra da Garoa | Limitação | Custo |
|---|---|---|---|---|
| [Modeling Perception and Awareness in Splinter Cell: Blacklist](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter28_Modeling_Perception_and_Awareness_in_Tom_Clancy's_Splinter_Cell_Blacklist.pdf). Martin Walsh, Ubisoft Toronto, 2015 | Fazer a percepção parecer justa. Som soma distância entre áreas e pontos de passagem; visão enche um medidor; mudanças no ambiente viram evento, e a primeira testemunha fica com ele | Salas e aberturas (M1); memória de portas (M2) | O próprio autor diz que o modelo serve a interiores, não a áreas abertas. Várias criaturas por fase | Baixo |
| [Infected AI in The Last of Us](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter33_Infected_AI_in_The_Last_of_Us.pdf). Mark Botta, Naughty Dog, 2015 | Criar tipos de inimigo sem duplicar código. Uma classe, dados por tipo e uma lista de habilidades por prioridade. A ecolocalização foi abandonada: era complexa e confundia quem jogava | Um perfil por criatura; criatura cega sem "ver" pelo som | Muita animação por trás | Baixo |
| [Human Enemy AI in The Last of Us](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter34_Human_Enemy_AI_in_The_Last_of_Us.pdf). Travis McIntosh, Naughty Dog, 2015 | Buscar e atacar em grupo sem parecer trapaça. Um ponto só para checar visão, de 1 a 2 s para detectar, mapa de busca e notas que se multiplicam | Nota de indícios (M1); visão com um ponto (depois do TCC) | Equipe grande, muitos inimigos | Médio |
| [Building an AI Sensory System](https://www.gamedeveloper.com/programming/building-an-ai-sensory-system-examining-the-design-of-i-thief-the-dark-project-i-). Tom Leonard, Looking Glass, 2003 | Sentidos em níveis, não em sim ou não. Visibilidade soma luz, movimento e exposição | Faixas de reação da margem | Fala mais de visão que de som | Baixo |
| [Postmortem de Thief](https://media.gdcvault.com/GD_Mag_Archives/GDM_July_1999.pdf). Tom Leonard, Game Developer Magazine, julho de 1999 | Propagar som em tempo real por um banco de salas. Conta também que cerca de quatro quintos do código de IA foram jogados fora | Salas ligadas por aberturas; protótipo antes da arte | Tecnologia de 1998 | Baixo |
| [The AI Systems of Left 4 Dead](https://steamcdn-a.akamaihd.net/apps/valve/2009/ai_systems_of_l4d_mike_booth.pdf). Michael Booth, Valve, 2009 | Alternar tensão e alívio. Pico de 3 a 5 s, descanso de 30 a 45 s. Ajusta o ritmo, não a dificuldade | Extra M6 | Pensado para hordas e quatro jogadores | Baixo |
| [The Illusion of Intelligence, Halo](https://halo.bungie.org/misc/gdc.2002.haloai/talk.html). Chris Butcher e Jaime Griesemer, Bungie, 2002 | Parecer inteligente. No teste deles, só aumentar a resistência levou "muito inteligente" de 8% para 43%. Decisões que não aparecem fazem o inimigo parecer pior | Letalidade igual nas duas partidas do teste; todo estado tem som ou pose | Jogo de tiro | Baixo |
| [Three States and a Plan: The AI of F.E.A.R.](https://pages.cs.wisc.edu/~dyer/cs540/handouts/gdc2006_orkin_jeff_fear.pdf). Jeff Orkin, Monolith, 2006 | Evitar estados demais. Três estados e um planejador (GOAP). O autor explica que o comportamento de esquadrão surge da situação, não de um plano de grupo | Cinco estados e variedade vinda do cenário | O planejador só compensa com muitas ações | Baixo para a lição, alto para o GOAP |
| [Tecnologia de Assassin's Creed Shadows](https://www.ubisoft.com/es-es/game/assassins-creed/news/4XbPPtFyQEtIMWrA9xVDmZ/assassins-creed-shadows-tech-q). Ubisoft, 2025 | Clima que muda o jogo. A chuva cobre passos e faz personagens buscarem abrigo | Chuva como cobertura (M1) | Página curta, sem detalhe técnico | Baixo |
| [Neil Druckmann sobre The Last of Us Part II](https://blog.playstation.com/archive/2019/10/09/neil-druckmann-discusses-new-the-last-of-us-part-ii-details/). PlayStation Blog, 2019 | Inimigos que parecem pessoas, com nomes; cães que seguem rastro de cheiro | Rastro como informação que envelhece | Divulgação, não descrição técnica | – |
| [The Making of Amnesia: The Bunker](https://www.superjumpmagazine.com/the-making-of-amnesia-the-bunker), 2024; [GamingBolt](https://gamingbolt.com/?p=546674) e [DualShockers](https://www.dualshockers.com/amnesia-the-bunker-interview-need-to-know/), 2023. Entrevistas com Fredrik Olsson, Frictional | Um só monstro em um espaço pequeno. No começo ele frequentava áreas iluminadas, e os jogadores achavam que o gerador não servia para nada. A equipe mudou. Buscam imprevisível sem ser aleatório | Referência mais próxima do nosso escopo | Entrevistas, sem código | Baixo |
| [Crafting the complex, chaotic ecosystem of Rain World](https://gamedeveloper.com/design/crafting-the-complex-chaotic-ecosystem-of-i-rain-world-i-), 2017 | Criaturas com vida própria, atraídas por salas diferentes | Reação por tipo de som | Exige muitas criaturas soltas | Alto |
| [Inside the AI of S.T.A.L.K.E.R.](https://www.gamedeveloper.com/pc/interview-inside-the-ai-of-i-s-t-a-l-k-e-r-i-). Dmitriy Iassenev, GSC, 2008 | Simular longe do jogador com menos detalhe, e investir em ferramentas de depuração | Painel "por quê" desde o M1 | Mundo aberto | Baixo para as ferramentas, alto para a simulação |

## Só o resumo estava acessível

| Referência | O que o resumo diz | Uso |
|---|---|---|
| [The AI of Horizon Zero Dawn](https://www.guerrilla-games.com/read/the-ai-of-horizon-zero-dawn), Guerrilla, 2017 | Junta um planejador (HTN) com notas (utility) e coordena grupos. Os slides em PDF não foram lidos | Nenhum no TCC |
| [Squad Coordination in Days Gone](https://www.gdcvault.com/play/1027237/AI-Summit-Squad-Coordination-in), Tobias Karlsson, Bend Studio, 2021 | Esquadrões formados na hora, leitura de espaço aliado e inimigo e um valor de moral | Nenhum no TCC |
| [Third Eye Crime](https://ojs.aaai.org/index.php/AIIDE/article/view/12663), Damián Isla, Moonshot, 2013 | Mapa de probabilidade de onde o jogador pode estar | Alternativa de busca, se cinco salas virarem vinte |

## Análise externa

| Referência | O que afirma | Cuidado |
|---|---|---|
| [The Perfect Organism: the AI of Alien: Isolation](https://www.gamedeveloper.com/design/the-perfect-organism-the-ai-of-alien-isolation), Tommy Thompson, 2017, com respostas de Andy Bray, e [a revisão de 2020](https://www.gamedeveloper.com/design/revisiting-the-ai-of-alien-isolation) | O diretor conhece o mapa e passa **regiões** ao alien, nunca a posição. Um medidor de ameaça alterna pressão e alívio. O "aprendizado" é comportamento destravado por condições | Análise de fora, embora com respostas do programador. É a base do nosso extra M6 |

## Fontes secundárias, usadas com cautela

| Referência | O que aproveitei | Por que é fraca |
|---|---|---|
| [Crítica de A Quiet Place: The Road Ahead](https://www.dualshockers.com/a-quiet-place-the-road-ahead-review/), Jaime Tugayev, 2024 | Para o crítico, o medidor de ruído logo fica redundante | Opinião de uma pessoa |
| [ECHO](https://www.unrealengine.com/en-US/developer-interviews/become-your-own-worst-enemy-in-echo), entrevista com Martin Emborg | Aprendizado complexo parecia aleatório para quem jogava | A página não abriu; li só o resumo da busca |
| [Rooms and Portals, Wwise](https://audiokinetic.com/en/blog/rooms-and-portals-with-wwise-spatial-audio) | Ferramentas de áudio comerciais usam o mesmo modelo de salas e aberturas | Material do fabricante |
| [Splinter Cell: Chaos Theory](https://en.wikipedia.org/wiki/Tom_Clancy%27s_Splinter_Cell:_Chaos_Theory) | O jogo já comparava o ruído do jogador ao do ambiente | Wikipédia |
| [Metal Gear Solid V](https://metalgear.fandom.com/wiki/Revenge_System_(enemy_preparedness)) | Inimigos se equipam contra a tática que você repete | Wiki de fãs |
| [Mr. X em Resident Evil 2](https://vgr.com/?p=41067) | Perseguidor que se anuncia pelos passos | Site de notícias |

**Leitura honesta:** ouvir o ambiente para se esconder não é ideia nova. Chaos Theory já fazia algo parecido em 2005. O que pode ser nosso é a cidade de São Paulo como fonte desse barulho, e a regra valer igual para os dois lados.

## Documentação e código da Unreal

A documentação on-line já descreve a 5.9. Por isso, tudo foi conferido no código da 5.7.4 instalada.

| Assunto | O que a documentação diz | O que o código da 5.7.4 mostra |
|---|---|---|
| [AI Perception](https://dev.epicgames.com/documentation/en-us/unreal-engine/ai-perception-in-unreal-engine) | Sentidos configuráveis. Não menciona paredes na audição | `AISense_Hearing.cpp` usa distância em linha reta e registra o autor do som |
| [StateTree](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-state-tree-in-unreal-engine) | Máquina de estados em árvore | Desligado por padrão, não é beta, já escolhe estado por nota |
| [Environment Query System](https://dev.epicgames.com/documentation/unreal-engine/environment-query-system-overview-in-unreal-engine) | Consultas de posição; teste próprio só em C++ | Traz testes de distância, linha de visão e caminho |
| [Smart Objects](https://dev.epicgames.com/documentation/en-us/unreal-engine/smart-objects-in-unreal-engine---overview) | A página só carregou o título | O plugin depende de Gameplay Abilities, de um beta e de um experimental |

## Correções ao documento original

| O que o documento supunha | O que a fonte sustenta |
|---|---|
| A página de Assassin's Creed Shadows serviria para neblina, sombra e luz | Ela fala de chuva, passos e abrigo. Para os outros temas é preciso outra fonte |
| O post de The Last of Us Part II serviria para comunicação por assobios | Ele fala de cães e de nomes, não de assobios. É preciso outra fonte |
| Alien: Isolation simula aprendizado | São comportamentos destravados por condição, sem aprender de fato |
| Room Database de Thief | Confirmado no artigo de 1999. O de 2003 não cita o termo |
| Audição a 40% na chuva forte, para tudo | Um multiplicador também cortaria tiros e valeria dentro de casa. Trocado por ruído de fundo |
| Poça e vidro como ruído **e** como multiplicador de piso | Conta o mesmo efeito duas vezes. Trocado por uma tabela única |

## Ideias deste projeto

Não encontrei nas fontes lidas. Isso não garante que sejam inéditas.

- A chuva entra pelas janelas pelo mesmo caminho do som, então abrir uma janela é uma escolha.
- O telefone fora do gancho une duas salas pelo som.
- O registro de depuração vira a Reconstituição do escritório mental.
- Som real some na chuva e alucinação não.
- Vizinha de Cima, Carro do Som, Telefonista, Vigia e Infiltrado.

## Não verificado

| Fonte | Motivo |
|---|---|
| Entrevista do AVP Galaxy sobre Alien: Isolation | Bloqueou a leitura |
| Palestra "The Last of Us: Human Enemy AI", GDC Vault | Vídeo sem acesso. O capítulo do mesmo autor foi lido |
| Hello Neighbor | Só encontrei material de divulgação |
| Darkwood, Hitman, Dishonored, Prey, Hunt: Showdown, The Forest, Silent Hill | Não pesquisados. Nenhum era necessário para as decisões do M1 |
