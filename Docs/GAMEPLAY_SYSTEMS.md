# Sistemas de gameplay

Atualize a coluna de estado no mesmo commit que mudar o sistema. Os sistemas das fases 1 e 2b são protótipo: passam nos testes, mas ainda não foram avaliados por jogadores.

Estados: `Implementado e validado`, `Implementado e não validado`, `Planejado`, `Bloqueado`, `Aguardando decisão`, `Descartado`.

| Sistema | Estado | Fase | Depende de |
|---|---|---|---|
| Movimentação | Implementado, aguardando playtest | 1 | n/a |
| Câmera por zonas | Implementado, aguardando playtest | 1 | Movimentação |
| Câmera de terceira pessoa | Descartado, com remoção pendente ([D-010](DECISIONS.md)) | 1 | Movimentação |
| Interação de teste | Implementado, aguardando playtest | 1 | Movimentação |
| Interação unificada | Bloqueado | 2 | Especificação de um puzzle |
| Mira e ataque de teste | Implementado, aguardando playtest | 2b | Câmera |
| Inventário e recursos | Aguardando decisão | 4 | Mecânica central, regras de cura e recarga |
| Persistência (save) | Planejado | 4 | IDs estáveis nos objetos |
| Combate | Aguardando decisão | 5 | Esquema de controle, A ou B |
| Inimigo comum | Planejado | 6 | Combate |
| Investigação e escritório mental | Aguardando decisão | 7 | Design do escritório, mecânica central |
| Sanidade e ramificação | Aguardando decisão | 8 | Aprovação da equipe |
| Inimigo perseguidor | Aguardando decisão | n/a | Ideia não aprovada |

## Fase 1: movimentação, câmera e interação de teste

**Mapa:** `Content/TDG/Prototypes/Camera/L_Prototype_Camera`, com sala, corredor em L, segunda sala, obstáculos, duas portas, um objeto interativo e pelo menos cinco zonas de câmera, uma delas com inversão proposital de 180°.

**Personagem:** cápsula com indicador visível de frente. Velocidade e rotação vêm de um Data Asset.

**Regras de câmera**

- A zona atual permanece ativa até o jogador sair dela, salvo entrada em zona de prioridade maior.
- Zonas vizinhas se sobrepõem na passagem.
- Portas não ficam na fronteira entre duas zonas.
- A caixa de saída de uma zona é maior que a de entrada, para a câmera não alternar em cima da linha.
- A porta fecha sozinha quando o jogador se afasta. Fechá-la à mão poderia esconder o personagem atrás dela.

**Regras de movimento**

- Tanque: esquerda e direita giram; frente e trás seguem a frente do personagem.
- Relativo à câmera: o direcional segue o enquadramento. Após um corte, a referência antiga vale até o direcional ser solto ou mudar bastante de direção.

**Regras de interação**

- Detectar objetos próximos, selecionar um só por distância e direção, dar feedback visual, interagir e mudar o estado do objeto.
- O objeto não sabe qual câmera está ativa.

**Critérios de aceite**

- [ ] A, B e C percorrem o mesmo trajeto, com troca por tecla e sem reiniciar o mapa.
- [ ] Parado na fronteira entre zonas, a câmera não alterna.
- [ ] Segurando o direcional durante um corte, o personagem não inverte a direção.
- [ ] A mesma porta funciona nas três opções sem código específico de câmera.
- [ ] Testes automatizados cobrem a escolha de zona e a conversão de direção.
- [ ] Observações de playtest registradas em [DECISIONS.md](DECISIONS.md).

## Fase 2b: mira e ataque de teste

**Mapa:** o mesmo da Fase 1, com quatro alvos parados e um que avança. Os parados caem com um acerto; o que avança, com três.

**Regras de mira**

- Segurar a mira ergue a arma e prende os pés, nas três opções. O disparo só sai com a arma no alto.
- Com câmera fixa, a arma trava no alvo mais próximo à frente do corpo. Alvo atrás do corpo, atrás de parede ou já caído não conta.
- `A` e `D` passam para outro alvo daquele lado: o lado do corpo na opção A, o lado da tela na opção B. Sem alvo, o direcional vira o corpo.
- Em terceira pessoa, a arma segue o centro da tela e a câmera se aproxima.
- Se o alvo travado estiver fora do quadro, uma seta na borda aponta para ele.

**Regras de ataque**

- O golpe sai do corpo. Parede e porta fechada bloqueiam, mesmo que a câmera enxergue o alvo.
- Sem mirar, o ataque é um golpe de faca para a frente do corpo.
- Dano, alcance, raio e tempos ficam em `DA_Pistol` e `DA_Knife`.

**Regras do alvo que avança**

- Espera o jogador entrar na Sala 2, anda em linha reta, para em obstáculos e recua ao encostar. Não causa dano e não desvia: percepção e navegação são da Fase 6.

**Critérios de aceite**

- [ ] O mesmo alvo recebe o mesmo dano em A, B e C, sem código de combate por câmera.
- [ ] A troca de alvo vai para o lado pedido, inclusive com a câmera de frente para o personagem.
- [ ] Os cinco alvos podem ser derrubados nas três opções.
- [ ] Observações de playtest registradas em [DECISIONS.md](DECISIONS.md).

## Fases seguintes

Critérios de aceite vindos do quadro da equipe. As regras serão detalhadas no início de cada fase.

| Sistema | Aceite |
|---|---|
| Interação unificada | Uma interação comum funciona, dá feedback e permite uma condição de puzzle |
| Inventário | Adquirir, consultar e usar um item de teste, com estado persistente |
| Combate | Um encontro com arma à distância e corpo a corpo, sem lógica duplicada por câmera |
| Inimigo comum | Percebe, aproxima, ataca, recupera e reage, com perigo legível |
| Escritório mental | Entrada, saída e uma investigação pequena completa |
| Sanidade | Uma consequência reproduzível e com feedback |
