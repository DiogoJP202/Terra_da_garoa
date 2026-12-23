# Changelog

Formato inspirado em [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/). Versões seguem `vX.Y.Z`; antes da `v1.0.0`, cada versão menor marca o fim de uma fase.

## [Não lançado]

Nada ainda.

## v0.1.0 (23/12/2026)

Base técnica, sem gameplay. Fim da Fase 0.

### Adicionado

- Repositório Git local com Git LFS para binários.
- Categoria de log `LogTDG` e testes de fumaça do módulo e do mapa padrão.
- Mapa inicial `L_Dev_Startup`.
- Scripts de diagnóstico, geração de solution, compilação, testes e abertura do editor.
- Documentação inicial.

### Alterado

- Mapa padrão: do OpenWorld da engine para `L_Dev_Startup`.
- Ray Tracing desligado.
- Plugin VisualStudioTools marcado como opcional.

### Removido

- Plugin AndroidFileServer desligado, e a seção com token gerado saiu de `DefaultEngine.ini`.
