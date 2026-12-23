# Registro de decisões

Adicione novas entradas no fim. Decisão revertida não é apagada: muda para `Substituída por D-0XX`.

Estados: `Aceita`, `Provisória`, `Aberta`, `Substituída`.

| ID | Decisão | Estado |
|---|---|---|
| [D-001](#d-001-unreal-engine-574) | Unreal Engine 5.7.4 | Aceita |
| [D-002](#d-002-projeto-blank-c) | Projeto Blank C++ | Aceita |
| [D-003](#d-003-um-único-módulo-c) | Um único módulo C++ | Aceita |
| [D-004](#d-004-referência-de-desempenho-é-gpu-integrada) | Referência de desempenho é GPU integrada | Aceita |
| [D-005](#d-005-ray-tracing-desligado) | Ray Tracing desligado | Aceita |
| [D-006](#d-006-renderer-escolhido-por-medição) | Renderer escolhido por medição | Aberta |
| [D-007](#d-007-git-com-lfs-e-github-privado) | Git com LFS e GitHub privado | Aceita |
| [D-008](#d-008-visualstudiotools-é-opcional-e-não-versionado) | VisualStudioTools opcional | Aceita |
| [D-009](#d-009-combate-único-entre-perspectivas) | Combate único entre perspectivas | Aceita |
| [D-010](#d-010-perspectiva-e-esquema-de-controle) | Perspectiva e controles | Aberta |
| [D-011](#d-011-mecânica-central) | Mecânica central | Aberta |
| [D-012](#d-012-sem-gameplay-ability-system-e-sem-gameplay-cameras) | Sem GAS e sem Gameplay Cameras | Aceita |

---

## D-001: Unreal Engine 5.7.4

- **Data:** 23/12/2026
- **Problema:** fixar uma versão para toda a equipe.
- **Alternativas:** 5.9.0, que traz integração MCP experimental.
- **Decisão:** 5.7.4 para todos.
- **Justificativa:** é a versão usada nos projetos anteriores da equipe. A 5.9 disponível era a primeira da série, sem uso pela equipe.
- **Consequências:** atualizar a engine passa a ser uma decisão registrada, feita em branch própria.

## D-002: Projeto Blank C++

- **Data:** 23/12/2026
- **Problema:** escolher a base do projeto.
- **Alternativas:** Third Person Template.
- **Decisão:** manter o Blank C++ já criado.
- **Justificativa:** o template da 5.7 traz três variantes de gameplay e coloca a câmera dentro do personagem, acoplamento que o projeto precisa evitar.
- **Consequências:** movimentação e câmera serão escritas por nós. Um manequim animado pode ser adicionado depois como conteúdo.

## D-003: Um único módulo C++

- **Data:** 23/12/2026
- **Alternativas:** módulos separados por sistema ou para testes.
- **Decisão:** um módulo, organizado em pastas por feature.
- **Justificativa:** vários módulos ajudam equipes e bases de código maiores.
- **Consequências:** as fronteiras entre sistemas dependem de disciplina e revisão, não do compilador.

## D-004: Referência de desempenho é GPU integrada

- **Data:** 23/12/2026
- **Problema:** definir em qual máquina o jogo precisa rodar bem.
- **Alternativas:** GPU dedicada de entrada.
- **Decisão:** notebook com Ryzen 7 5825U e Radeon integrada.
- **Justificativa:** combina com a estética, amplia o público e pode ser medida no dia a dia.
- **Consequências:** efeitos caros precisam se justificar por medição. A meta de 60 FPS é provisória, a confirmar com a equipe.

## D-005: Ray Tracing desligado

- **Data:** 23/12/2026
- **Problema:** o template da 5.7 vem com Ray Tracing ligado.
- **Decisão:** `r.RayTracing=False` e remoção da opção de proxies.
- **Justificativa:** a Unreal informa que a GPU de referência não oferece suporte, nenhum objetivo visual depende disso, e a opção gera variações extras de shaders.
- **Consequências:** reativar exige reiniciar o editor e recompilar shaders.

## D-006: Renderer escolhido por medição

- **Data:** 23/12/2026
- **Problema:** decidir sobre Lumen, Virtual Shadow Maps, Substrate, antialiasing, Forward e luz estática.
- **Decisão:** aberta. Os padrões ficam como estão até a medição da Fase 1.
- **Justificativa:** desligar recursos sem medir seria tão arbitrário quanto ligá-los.
- **Consequências:** a decisão precisa sair **antes** da produção de arte. Método em [TECHNICAL_ARCHITECTURE.md](TECHNICAL_ARCHITECTURE.md#renderização).

## D-007: Git com LFS e GitHub privado

- **Data:** 23/12/2026
- **Problema:** versionar binários com 2 ou 3 pessoas editando na Unreal.
- **Alternativas:** outro serviço Git; decidir depois.
- **Decisão:** Git com LFS. O remoto será um repositório privado no GitHub, ainda não criado.
- **Justificativa:** o GitHub oferece bloqueio de arquivos do LFS, necessário para binários em equipe, e tem plano gratuito suficiente para começar.
- **Consequências:** o plano gratuito inclui 10 GiB de armazenamento e 10 GiB de banda por mês ([documentação](https://docs.github.com/en/repositories/working-with-files/managing-large-files/about-storage-and-bandwidth-usage)). O atributo `lockable` só entra com o remoto. **Até lá existe uma única cópia do projeto.**

## D-008: VisualStudioTools é opcional e não versionado

- **Data:** 23/12/2026
- **Problema:** o Visual Studio instalou seu plugin de integração dentro do projeto.
- **Alternativas:** versionar o plugin; removê-lo.
- **Decisão:** marcar como `Optional` no `.uproject` e ignorar no Git.
- **Justificativa:** é uma ferramenta pessoal de IDE. Quem não usa Visual Studio não deve compilar nem depender dela.
- **Consequências:** cada programador instala a sua cópia pelo Visual Studio.

## D-009: Combate único entre perspectivas

- **Data:** reunião de gameplay anterior a 23/12/2026
- **Decisão:** um sistema de combate compartilhado, sem versões por câmera.
- **Consequências:** dano, estados e uso de armas não podem consultar a câmera ativa.

## D-010: Perspectiva e esquema de controle

- **Data:** aberta em 23/12/2026
- **Alternativas:** A, câmera fixa com tanque; B, câmera fixa com movimento relativo; C, terceira pessoa; ou combinação.
- **Decisão:** aberta. A Fase 1 gera uma recomendação e a Fase 2b, com mira e ataque, permite decidir.
- **Justificativa:** a equipe pediu comparação de movimento, interação e combate no mesmo trecho.

## D-011: Mecânica central

- **Data:** aberta em 23/12/2026
- **Alternativas:** escritório mental e investigação, sanidade, recarga interativa, cura contextual.
- **Decisão:** aberta. Precisa sair antes do inventário (portão G2 do [roadmap](ROADMAP.md)).

## D-012: Sem Gameplay Ability System e sem Gameplay Cameras

- **Data:** 23/12/2026
- **Problema:** escolher entre sistemas prontos da Unreal e componentes próprios.
- **Decisão:** componentes próprios e simples.
- **Justificativa:** o escopo atual tem duas armas e poucos estados, e o Gameplay Cameras é experimental na 5.7.
- **Consequências:** reavaliar o GAS se surgirem muitos efeitos temporários combinados.
