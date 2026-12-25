# Equipe e cartões

> **Proposta.** Os cartões são sugestões para copiar, depois que a equipe concordar. No Trello, até agora, só entraram quatro cartões de teste, em 25/12/2026.

## O que preciso de cada um primeiro

| Pessoa | Primeiro pedido | Por que agora |
|---|---|---|
| **Luiz** | Uma planta em que as salas formam uma volta e a ficha do puzzle | A volta é o que torna a criatura justa. O puzzle libera o M2 |
| **Felipe** | Doze sons, no lugar dos provisórios | O jogo depende do ouvido, e os sons atuais são feitos por script |
| **Thiago** | Um corpo próprio no esqueleto do boneco, mesmo que simples | O boneco provisório, feito por script, provou o caminho. Falta passar por ele o trabalho de um artista |
| **Diogo** | Jogar com fone, no seco e na chuva, e aplicar o teste com 5 pessoas de fora | Sem os jogadores, não há como saber se funciona |

Nenhum desses pedidos trava o M1. Ele usa caixas cinza e sons feitos por script.

## Pedidos por área

**Luiz, game design e narrativa**
- O que é a criatura e por que está ali. A função está em [CREATURES](CREATURES.md); a história é sua.
- Ela morre ou só fica atordoada? O que acontece quando pega o jogador?
- Quais documentos ensinam o comportamento dela sem contar a regra.
- Um puzzle ligado ao telefone, no formato da ficha que o Diogo vai mandar.
- Planta com pelo menos duas saídas por sala interna, uma janela no corredor principal e a TV fora do caminho.

**Thiago, arte 3D**
- Portas com o pivô na dobradiça; janela que abre; TV com tela separada; telefone com o fone separado do gancho.
- Estados que mudam a imagem: porta aberta e fechada; TV ligada; telefone fora do gancho.
- Colisão simples em tudo que se contorna.
- Porta com 0,90 m de vão, como já está em ART_PIPELINE. A criatura passa por ela no protótipo, então a porta definitiva já pode ser modelada. O corpo dela precisa caber em 0,60 m de largura.
- Animações do Ouvinte: parado, andar, correr, escutar, abrir porta, agarrar.
- Esconderijos não são necessários. Aqui o jogador se esconde no barulho.
- Escala, nomes e materiais seguem [ART_PIPELINE](../ART_PIPELINE.md).

**Felipe, áudio**
- Os doze sons de [SOUND](SOUND.md#sons-do-protótipo).
- O chamado da criatura: curto, grave e diferente de tudo na cidade. É o som mais importante do jogo.
- Um som por estado: ronda, alerta, caça e aviso de ataque.
- Uma chuva forte gravada ao ar livre, que emende sem corte. Dentro do prédio, o jogo abafa a mesma gravação conforme as portas e a janela.
- Os números de alcance são da programação. O volume e o caráter do som são seus. Se um som parecer mais alto ou mais baixo do que a tabela diz, avise.

**Diogo, programação**
- Arquitetura, integração, ferramentas de depuração, testes e medição.
- Ler cada etapa antes da próxima. Roteiro em [STUDY](STUDY.md).

## Cartões que já existem

| Cartão | Sugestão |
|---|---|
| [Decisões confirmadas](https://trello.com/c/AF6qmt5m) | Marcar a câmera fixa como decidida |
| [Inimigo comum](https://trello.com/c/9kJ5tQfK) | Virar o cartão principal do Ouvinte e apontar para os novos |
| [Perseguidor](https://trello.com/c/ShJ1ROIj) | Fora do TCC |
| [Sanidade](https://trello.com/c/5POkZ9fj) e [protótipo de sanidade](https://trello.com/c/aS8b9OwO) | Fora do TCC, se a equipe concordar |
| [Direção sonora](https://trello.com/c/uhfRA3bA) | Subir para P0: o som virou regra do jogo |
| [Planta](https://trello.com/c/FY6mRvdn) e [blockout](https://trello.com/c/DZuyzyz0) | Incluir as regras de sala e saída |
| [Playtest](https://trello.com/c/PEkuzBcK) | Juntar com o cartão 15 |

## Cartões sugeridos

Seguem o padrão do quadro: área, prioridade, aceite e evidência antes de concluir. As estimativas de cada um são da própria pessoa.

### Visão e decisões

**1. Confirmar entrega e exigências da banca**
- **Área:** Visão e decisões. **Com:** todos. **Prioridade:** P0. **Etapa:** agora
- **Objetivo:** saber quanto tempo existe e o que precisa ser entregue.
- **Descrição:** hoje só sabemos "até 3 meses". A data define se cabe algum extra.
- **Checklist:** data da entrega; formato (build, texto, vídeo); data da banca; regras do curso para o texto.
- **Depende de:** nada. **Estimativa:** quem falar com a coordenação define
- **Aceite:** data e lista escritas no cartão. **Evidência:** documento ou mensagem do curso

**2. Decidir o corte das fases 4, 5, 7 e 8**
- **Área:** Visão e decisões. **Com:** todos. **Prioridade:** P0. **Etapa:** M1
- **Objetivo:** caber em 3 meses sem deixar sistema pela metade.
- **Descrição:** a proposta está em `Docs/ROADMAP.md`. Inventário vira itens-chave, a arma só atordoa, o escritório mental vira uma cena e a sanidade sai.
- **Checklist:** ler a proposta; aceitar ou mudar cada linha; registrar em DECISIONS.
- **Depende de:** cartão 1. **Estimativa:** uma reunião
- **Aceite:** cada fase com destino definido. **Evidência:** ata

**3. Decidir a mecânica central depois do teste**
- **Área:** Visão e decisões. **Com:** todos. **Prioridade:** P0. **Etapa:** portão
- **Objetivo:** responder à D-011 com base em gente jogando.
- **Descrição:** o candidato é usar o barulho da cidade para se esconder.
- **Checklist:** ler o resultado dos 5 testes; comparar com os critérios; decidir; registrar.
- **Depende de:** cartão 15. **Estimativa:** uma reunião
- **Aceite:** D-011 deixa de estar aberta. **Evidência:** resultados do teste

### Game design e narrativa

**4. Ficha do Ouvinte**
- **Área:** Game design. **Com:** Thiago, Felipe. **Prioridade:** P0. **Etapa:** M1 a M3
- **Objetivo:** dar identidade à criatura sem mudar as regras.
- **Descrição:** quem é, por que é cega, o que quer, se morre, o que acontece ao pegar o jogador.
- **Checklist:** origem; três adjetivos para o som; três para a silhueta; morte ou atordoamento; o que o jogador perde ao ser pego.
- **Depende de:** nada. **Estimativa:** Luiz define
- **Aceite:** Thiago e Felipe conseguem começar só com a ficha. **Evidência:** ficha aprovada

**5. Puzzle do telefone**
- **Área:** Game design. **Com:** Diogo. **Prioridade:** P1. **Etapa:** M2
- **Objetivo:** uma investigação que rende uma ferramenta.
- **Descrição:** o jogador descobre um número e usa o orelhão para tirar a criatura do caminho. O telefone que ajuda fica longe da entrada e do objetivo: na recepção, a ligação atrapalha. Ver `Docs/AI/PROTOTYPE.md`.
- **Checklist:** onde está o número; pistas; solução; o que acontece no erro; caminho alternativo sem o telefone.
- **Depende de:** nada para escrever; M1 para testar. **Estimativa:** Luiz define
- **Aceite:** uma pessoa de fora resolve sem ajuda. **Evidência:** ficha e registro da partida

### Level design

**6. Planta do prédio em volta**
- **Área:** Level design. **Com:** Diogo, Thiago. **Prioridade:** P0. **Etapa:** antes do M3
- **Objetivo:** um espaço em que dá para fugir e se esconder no som.
- **Descrição:** de 6 a 9 ambientes, com medidas em metros.
- **Checklist:** toda sala interna com duas saídas; janela no corredor principal; TV fora do caminho; posição de cada telefone; enquadramentos que mostram ou deixam ouvir a criatura antes de ela chegar perto.
- **Depende de:** nada. **Estimativa:** Luiz define
- **Aceite:** a planta passa no teste T31 quando virar mapa. **Evidência:** desenho com medidas

### Programação

**7. M1: Ouvinte em caixas cinza**
- **Área:** Programação. **Com:** nenhuma. **Prioridade:** P0. **Etapa:** M1
- **Objetivo:** provar que o jogador entende e usa a regra do som.
- **Descrição:** cinco ambientes, uma criatura cega, seco e chuva forte. Ver `Docs/AI/PROTOTYPE.md`.
- **Checklist:** regras; salas e portas; mapa; passos; criatura; clima; áudio; painel; pacote.
- **Depende de:** plano do M1 aprovado. **Estimativa:** 2 a 4 h de implementação comigo, mais a sua leitura
- **Aceite:** testes do M1 passando. **Evidência:** pacote e relatório de testes

**8. M2: telefone, horários e memória de portas**
- **Área:** Programação. **Com:** Luiz. **Prioridade:** P1. **Etapa:** M2
- **Objetivo:** transformar investigação em ferramenta.
- **Descrição:** ver `Docs/AI/MILESTONES.md`.
- **Checklist:** telefone, pronto e aceito; chuva que acaba; sapato molhado; pisos; trem; memória de portas.
- **Depende de:** cartões 3 e 5, menos o telefone provisório. **Estimativa:** 1,5 a 3 h de implementação comigo
- **Aceite:** T13, T14, T16, T19, T35. **Evidência:** pacote

**9. Legendas de som**
- **Área:** Programação. **Com:** Felipe. **Prioridade:** P1. **Etapa:** M3
- **Objetivo:** quem não ouve bem também joga.
- **Descrição:** texto curto com o nome do som e o lado de onde vem.
- **Checklist:** lista de sons com legenda; tamanho legível em 360 linhas; opção de ligar; teste sem áudio.
- **Depende de:** cartão 12. **Estimativa:** dentro das horas do M3
- **Aceite:** T36, e uma pessoa termina a fase sem som. **Evidência:** gravação da partida

**10. Medir a IA no pacote**
- **Área:** Programação. **Com:** nenhuma. **Prioridade:** P0. **Etapa:** M1 e M7
- **Objetivo:** saber o custo real, no computador de referência.
- **Descrição:** meta provisória de 0,5 ms de CPU para uma criatura, com a GPU abaixo de 8 ms.
- **Checklist:** trecho fixo com caça; duas medições de cada; anotar em ARCHITECTURE. M1 feito em 24/12/2026.
- **Depende de:** cartão 7. **Estimativa:** dentro das horas de cada etapa
- **Aceite:** T25. **Evidência:** tabela de medições

### Áudio

**11. Doze sons provisórios**
- **Área:** Áudio. **Com:** Diogo. **Prioridade:** P0. **Etapa:** M1
- **Objetivo:** trocar os sons de script por sons que ajudam a entender.
- **Descrição:** a lista está em `Docs/AI/SOUND.md`. Qualidade de rascunho.
- **Checklist:** três passos; porta abrindo e batendo; TV; chuva; trovão; chamado; grito de alerta; passo da criatura; aviso de ataque.
- **Depende de:** nada. **Estimativa:** Felipe define
- **Aceite:** de olhos fechados, dá para dizer o que a criatura está fazendo. **Evidência:** arquivos WAV e nomes

**12. Voz e estados do Ouvinte**
- **Área:** Áudio. **Com:** Luiz. **Prioridade:** P0. **Etapa:** M3
- **Objetivo:** um som reconhecível para cada estado.
- **Descrição:** ronda, escuta (silêncio), alerta, caça, aviso de ataque e chamado.
- **Checklist:** três variações por som; chamado audível na chuva forte; aviso de ataque com pelo menos 0,5 s.
- **Depende de:** cartão 4. **Estimativa:** Felipe define
- **Aceite:** 3 pessoas identificam o estado só pelo som. **Evidência:** teste de escuta

### Arte 3D

**13. Personagem de teste animado**
- **Estado:** feito com um boneco provisório em 25/12/2026, aguardando a partida do Diogo. As regras estão em [ART_PIPELINE](../ART_PIPELINE.md#personagens). Falta escolher entre corpo rígido e com deformação, decidir quem anima o definitivo e passar pelo caminho um corpo do Thiago.
- **Área:** Arte 3D. **Com:** Diogo. **Prioridade:** P0. **Etapa:** antes do M3
- **Objetivo:** provar o caminho do Blender à Unreal com um personagem.
- **Descrição:** um boneco simples. O pedido era parado e andar; o jogo já tinha corrida, passo leve, giro e mira, então o boneco tem todas.
- **Checklist:** decidir corpo rígido ou com deformação; altura de cerca de 1,75 m, como em ART_PIPELINE; exportar; importar; tocar no jogo.
- **Depende de:** nada. **Estimativa:** Thiago define
- **Aceite:** anda no mapa de teste sem deslizar os pés de forma visível. **Evidência:** gravação e regras novas em ART_PIPELINE

**14. Objetos com estado**
- **Área:** Arte 3D. **Com:** Diogo. **Prioridade:** P1. **Etapa:** M2 e M3
- **Objetivo:** o jogador bate o olho e sabe o estado de cada coisa.
- **Descrição:** porta, janela, TV, telefone e orelhão.
- **Checklist:** pivô na dobradiça; fone separado; tela separada; colisão simples; legível em 360 linhas.
- **Depende de:** cartão 6 para as medidas. **Estimativa:** Thiago define
- **Aceite:** passa nas regras de arte. **Evidência:** objetos no mapa

### Produção e QA

**15. Teste com cinco jogadores**
- **Área:** Produção e QA. **Com:** Diogo, Luiz. **Prioridade:** P0. **Etapa:** portão
- **Objetivo:** decidir se seguimos com a ideia.
- **Descrição:** roteiro pronto em `Docs/AI/PROTOTYPE.md`.
- **Checklist:** 5 pessoas de fora; fone; ordem alternada; perguntas; arquivos CSV guardados; resumo de uma página.
- **Depende de:** cartão 7. **Estimativa:** cerca de 20 minutos por pessoa, mais a organização
- **Aceite:** tabela de critérios preenchida. **Evidência:** respostas e CSV

**16. Segunda rodada de teste**
- **Área:** Produção e QA. **Com:** todos. **Prioridade:** P1. **Etapa:** M7
- **Objetivo:** achar o que confunde na versão quase final.
- **Descrição:** cinco pessoas novas, do menu ao fim.
- **Checklist:** medir tempo; anotar onde param; perguntar sobre injustiça; listar correções por prioridade.
- **Depende de:** M3. **Estimativa:** a equipe define
- **Aceite:** 4 de 5 terminam. **Evidência:** relatório
