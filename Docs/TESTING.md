# Testes

## Testes automatizados

```powershell
.\Scripts\Invoke-Tests.ps1
```

O script abre o editor sem interface, executa os testes cujo nome começa com `TerraDaGaroa` e grava relatório e log em `Saved/Automation/`. Ele falha também quando nenhum teste corresponde ao filtro, para que um nome errado não pareça sucesso.

O tempo do jogo avança em passos fixos de 1/60 s. O resultado não depende da velocidade do computador, e os testes que andam pelo mapa terminam mais rápido que o tempo real.

| Teste | Protege contra |
|---|---|
| `TerraDaGaroa.Smoke.ModuleLoaded` | Módulo C++ que compila, mas não carrega |
| `TerraDaGaroa.Smoke.DefaultMapExists` | Mapa inicial renomeado ou movido, erro que só apareceria no jogo empacotado |
| `TerraDaGaroa.Locomotion.*` | Direção errada, trava do corte que não solta, tanque influenciado pela câmera |
| `TerraDaGaroa.Camera.*` | Câmera piscando na fronteira, personagem invertendo no corte, troca de modo que perde a câmera |
| `TerraDaGaroa.Interaction.*` | Seleção de alvo errada, interação através da parede, porta que só funciona em uma opção |
| `TerraDaGaroa.Playtest.*` | Dados de playtest incompletos ou contados em dobro |
| `TerraDaGaroa.Prototype.MapSetup` | Zona sem câmera, porta na fronteira entre zonas e luz que perderia a sombra por excesso de vizinhas |
| `TerraDaGaroa.Prototype.SameRouteInEverySetup` | Percurso que trava em A, B ou C. Joga o mapa inteiro com teclas simuladas |

### Como escrever

- Arquivos em `Source/TerraDaGaroa/Tests/`, dentro de `#if WITH_DEV_AUTOMATION_TESTS`.
- Nome: `TerraDaGaroa.<Sistema>.<Comportamento>`.
- Teste regras, não a engine. Regra que recebe valores e devolve valores é testável sem mapa, então prefira escrever assim o cálculo de direção e a escolha de zona de câmera.
- Todo bug corrigido em regra de gameplay ganha um teste.

## Verificação manual antes de integrar na `main`

- [ ] `Build-Project.ps1` compila sem erro.
- [ ] `Build-Project.ps1 -Target Game` compila sem erro. Detecta código que só funciona dentro do editor.
- [ ] `Invoke-Tests.ps1` passa.
- [ ] O mapa alterado abre e roda em Play sem erros em vermelho no Output Log.
- [ ] `git status` mostra apenas arquivos esperados.

## Regressão

Registre aqui o que o teste automatizado não cobre: passos, resultado esperado e origem do problema.

| Caso | Como verificar | Origem |
|---|---|---|
| Imagem nativa em Windows com escala | Com escala de 125%, abrir o jogo em tela cheia e conferir que a imagem não está borrada | A Unreal desliga a resolução nativa por padrão. Ver [D-014](DECISIONS.md) |
| Avisos vermelhos na tela | Abrir o pacote Development sem parâmetros e percorrer o mapa. Nenhum aviso da engine deve aparecer | O excesso de luzes com sombra só foi notado em uma imagem do pacote |

## Playtests

**Protocolo da Fase 1**

Teclado e mouse. Convide pessoas de fora do desenvolvimento. Não explique nada além das teclas, que aparecem na tela.

1. Abra o jogo de novo para cada participante. Cada abertura vira uma `sessao` nos dados.
2. Escolha a primeira opção com `1`, `2` ou `3`, seguindo a tabela abaixo.
3. A pessoa vai da primeira sala até o interruptor da última. O tempo conta sozinho.
4. Aperte `R` para voltar ao início, troque a opção e repita até completar as três.
5. Faça as três perguntas: onde você se perdeu? Quando o personagem não fez o que você queria? Qual versão causou mais tensão e qual causou mais irritação?

| Participante | Ordem |
|---|---|
| 1 | A, B, C |
| 2 | B, C, A |
| 3 | C, A, B |
| 4 | C, B, A |
| 5 | A, C, B |
| 6 | B, A, C |

A ordem muda porque quem repete o percurso já conhece o caminho, e a última opção sempre pareceria melhor.

**Dados:** `Saved/Playtests/playtest.csv`, dentro da pasta do jogo. Cada linha é um percurso, sem nada que identifique a pessoa. `inversoes_apos_corte` é o sinal mais direto de desorientação. Ignore linhas com `concluido` igual a 0.

**Antes de convidar alguém,** jogue você mesmo as três opções e ajuste os valores em `DA_Locomotion`. Um controle ruim por falta de ajuste não diz nada sobre a perspectiva.

**Relatório curto:** build testada, participantes sem dados pessoais, observações, decisão (manter, revisar ou descartar).

## Medição de desempenho

O mapa do protótipo tem um modo que percorre três câmeras fixas em 1080p e em 640×360, grava um CSV e uma imagem por passo e fecha o jogo em cerca de um minuto. No pacote Development:

```powershell
.\TerraDaGaroa.exe -TDGBench=nome -ResX=1920 -ResY=1080 -fullscreen
```

Os arquivos vão para `Saved/Benchmarks/nome/`. Meça na tomada, sem outros programas pesados, e repita: duas medições que divergem mais de 10% não valem. Se divergirem, compare `GameThreadTime`: quando ele dobra junto com a GPU em uma cena parada, a causa é outro programa, não o jogo.

## Imagens de cada câmera

O teste do percurso também fotografa cada enquadramento com o personagem dentro. Use depois de mexer em câmera, luz ou obstáculo. Na linha de comando do `UnrealEditor.exe`, com o editor fechado:

```text
TerraDaGaroa.uproject -game -fullscreen -ResX=1920 -ResY=1080 -TDGShots -ExecCmds="Automation RunTests TerraDaGaroa.Prototype.SameRouteInEverySetup;Quit"
```

As imagens vão para `Saved/Shots/`.

## Critérios de validação

Um sistema só é `Implementado e validado` quando os critérios de aceite de [GAMEPLAY_SYSTEMS.md](GAMEPLAY_SYSTEMS.md) foram verificados de fato, com data ou commit. Compilar não é validar.
