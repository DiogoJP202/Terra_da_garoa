# Testes

## Testes automatizados

```powershell
.\Scripts\Invoke-Tests.ps1
```

O script abre o editor sem interface, executa os testes cujo nome começa com `TerraDaGaroa` e grava relatório e log em `Saved/Automation/`. Ele falha também quando nenhum teste corresponde ao filtro, para que um nome errado não pareça sucesso.

| Teste | Protege contra |
|---|---|
| `TerraDaGaroa.Smoke.ModuleLoaded` | Módulo C++ que compila, mas não carrega |
| `TerraDaGaroa.Smoke.DefaultMapExists` | Mapa inicial renomeado ou movido, erro que só apareceria no jogo empacotado |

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

Nenhum caso ainda. Registre aqui o que o teste automatizado não cobre: passos, resultado esperado e origem do problema.

## Playtests

**Protocolo da Fase 1 (planejado)**

1. Pessoas de fora do desenvolvimento, sem explicação prévia dos controles além das teclas.
2. O mesmo trajeto nas opções A, B e C, com a ordem variando entre participantes.
3. Registro por opção: tempo de percurso, colisões com paredes, reversões de direção até um segundo após cada corte.
4. Três perguntas: onde você se perdeu? Quando o personagem não fez o que você queria? Qual versão causou mais tensão e qual causou mais irritação?

**Relatório curto:** build testada, participantes sem dados pessoais, observações, decisão (manter, revisar ou descartar).

## Medição de desempenho

O mapa do protótipo tem um modo que percorre três câmeras fixas em 1080p e em 640×360, grava um CSV e uma imagem por passo e fecha o jogo em cerca de um minuto. No pacote Development:

```powershell
.\TerraDaGaroa.exe -TDGBench=nome -ResX=1920 -ResY=1080 -fullscreen
```

Os arquivos vão para `Saved/Benchmarks/nome/`. Meça na tomada, sem outros programas pesados, e repita: duas medições que divergem mais de 10% não valem.

## Critérios de validação

Um sistema só é `Implementado e validado` quando os critérios de aceite de [GAMEPLAY_SYSTEMS.md](GAMEPLAY_SYSTEMS.md) foram verificados de fato, com data ou commit. Compilar não é validar.
