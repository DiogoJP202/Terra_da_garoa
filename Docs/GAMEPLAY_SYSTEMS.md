# Sistemas de gameplay

Atualize a coluna de estado no mesmo commit que mudar o sistema. Os sistemas da Fase 1 são protótipo: passam nos testes, mas ainda não foram avaliados por jogadores.

Estados: `Implementado e validado`, `Implementado e não validado`, `Planejado`, `Bloqueado`, `Aguardando decisão`.

| Sistema | Estado | Fase | Depende de |
|---|---|---|---|
| Movimentação | Implementado, aguardando playtest | 1 | n/a |
| Câmera por zonas | Implementado, aguardando playtest | 1 | Movimentação |
| Câmera de terceira pessoa | Implementado, aguardando playtest | 1 | Movimentação |
| Interação de teste | Implementado, aguardando playtest | 1 | Movimentação |
| Interação unificada | Bloqueado | 2 | Especificação de um puzzle |
| Mira e ataque de teste | Planejado | 2b | Câmera |
| Inventário e recursos | Aguardando decisão | 4 | Mecânica central, regras de cura e recarga |
| Persistência (save) | Planejado | 4 | IDs estáveis nos objetos |
| Combate | Aguardando decisão | 5 | Perspectiva definitiva |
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
