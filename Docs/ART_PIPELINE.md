# Pipeline de arte

**Estado:** o caminho do Blender à Unreal foi percorrido com 13 objetos provisórios da rua de teste ([D-017](DECISIONS.md)). Escala, eixos, colisão e filtro das texturas estão confirmados. Ainda falta passar por ele um objeto feito por artista, e a equipe precisa aprovar paleta, densidade de textura e resolução da imagem.

Os objetos da rua servem de exemplo: fontes em `Art/Street/`, importados em `Content/TDG/Prototypes/Street/`.

**O que o computador confere sozinho.** O teste `TerraDaGaroa.Art` reprova nome fora do padrão, textura grande, filtrada, com mipmaps ou fora de potência de dois, malha com Nanite, asset definitivo que dependa de `Prototypes/` e mapa sem estilo visual. Rode `.\Scripts\Invoke-Tests.ps1 -Filter TerraDaGaroa.Art` depois de importar.

## Nomes

Em inglês, como o resto dos identificadores, sem acentos, espaços ou cedilha. Prefixo indica o tipo; sufixo numérico indica variação.

| Tipo | Padrão | Exemplo |
|---|---|---|
| Malha estática | `SM_Nome_01` | `SM_Phone_01` |
| Malha esquelética | `SK_Nome` | `SK_Protagonist` |
| Material | `M_Nome` | `M_PSX` |
| Instância de material | `MI_Nome` | `MI_Phone` |
| Textura | `T_Nome_Sufixo` | `T_Phone_D` |
| Animação | `A_Personagem_Acao` | `A_Protagonist_Walk` |
| Blueprint | `BP_Nome` | `BP_Phone` |
| Som | `S_Nome` | `S_DoorCreak` |

Sufixos de textura: `_D` cor, `_N` normal, `_E` emissivo, `_M` máscara.

## Escala e orientação

- Unreal: 1 unidade = 1 cm. No Blender, unidade métrica com escala 1,0, modelando em metros reais.
- Referências: personagem com cerca de 1,75 m; porta com 2,10 × 0,90 m; pé-direito interno de 2,70 m.
- Na Unreal, a frente do objeto é **+X** e o topo é **+Z**.
- No Blender, modele com a frente em **+X** e o topo em **+Z**, igual à Unreal.
- O lado **+Y** do Blender vira **-Y** na Unreal, porque os dois eixos crescem para lados opostos. O objeto não fica espelhado: só não estranhe ao posicionar.
- Aplique rotação e escala no Blender (Ctrl+A) antes de exportar.

## Pivôs

| Objeto | Pivô |
|---|---|
| Prop de chão | Centro da base |
| Prop de parede | Centro da face que encosta na parede |
| Porta | Eixo da dobradiça, na base |
| Peça modular | Canto inferior, alinhado à grade |
| Peça que o código gira, como o disco do orelhão | O centro do giro |
| Mão que o código move | A ponta do dedo indicador, com o antebraço para +X |

## Colisão

- Formas simples criadas no Blender com o prefixo `UCX_`, o nome exato da malha e um número: `UCX_SM_Phone_01_00`, `UCX_SM_Phone_01_01`.
- Prop pequeno e decorativo pode ficar sem colisão. Evite colisão complexa por polígono.

## Geometria

O estilo prende os vértices a uma grade, e por isso eles tremem quando a câmera ou o objeto se movem. Três cuidados evitam que isso vire defeito:

- **Chão e parede divididos em faces de até 1 m** perto da câmera. Em faces grandes, a distorção entorta demais a textura.
- **Peças vizinhas com vértices nos mesmos pontos.** Se um lado tem um vértice onde o outro não tem, abre-se uma fresta que pisca.
- **Detalhe pequeno vai na textura.** Uma maçaneta modelada com 2 cm some ou pula de lugar a 360 linhas.

A distorção e o tremor são só desenho: colisão e mira usam a malha original.

## Texturas

| Regra | Valor | Estado |
|---|---|---|
| Densidade | 64 px por metro | Usada na rua, **aguardando aprovação da equipe** |
| Tamanho | Até 256 px, em potência de dois | Conferido por teste |
| Filtro | Nearest | Conferido por teste |
| Mipmaps | Desligados | Conferido por teste. Na rua não houve cintilação que incomodasse, porque a câmera é fixa |
| Compressão | `UserInterface2D (RGBA)`, sem compressão de blocos | Usada na rua |
| Paleta | n/a | **Aguardando decisão da equipe** |

Com 64 px por metro, um pixel da textura equivale a cerca de um pixel da imagem a 5 m da câmera.

**Texto na textura:** a placa da rua, com letras de 10 cm, mal se lê a 360 linhas. O que o jogador precisa ler deve aparecer também na interface.

## Materiais

Um só material-base, `M_PSX`, em `Content/TDG/Materials/`. Crie uma instância (`MI_`) por superfície e mexa nos parâmetros. **Material novo do zero não treme nem distorce**, e fica fora do estilo.

| Parâmetro | Uso |
|---|---|
| `Texture`, `Tint` | Textura de cor e tom que a multiplica. Duas casas usam a mesma parede com tons diferentes |
| `Glow` | Brilho próprio: janela acesa, lâmpada |
| `Roughness`, `Specular` | Brilho das luzes. Chão molhado usa 0,24 e 0,7; superfície seca, o padrão |
| `Opacity` | Transparência por pontos, junto com o alfa da textura. Exige trocar o `Blend Mode` da instância para `Masked` |

Pixel grande, redução de cores e dithering são aplicados na imagem inteira. **Não os pinte na textura.**

**Transparência** é feita por pontos, e não por mistura: custa pouco e não tem problema de ordem. Só garoa e luz de poste usam mistura, porque apenas somam luz.

**Chão molhado:** o alfa da textura do asfalto marca as poças. Por elas se vê uma cópia de cabeça para baixo do que está aceso, colocada sob o chão. Só vale para o que brilha, e a cópia precisa acompanhar o original se ele mudar de lugar.

## Iluminação

A luz é dinâmica, sem lightmaps ([D-006](DECISIONS.md)).

- Cada luz com sombra pode alcançar até três outras. Passou disso, a engine desliga a sombra de alguma e avisa em vermelho na tela. Desligue `Cast Shadows` nas de preenchimento.
- Limite o raio de cada luz (`Attenuation Radius`) ao ambiente dela.
- Não há reflexo em tempo real: evite materiais que dependam de espelhar a cena.

## Exportação do Blender

1. Um arquivo `.blend` por asset ou família de assets, em `Art/<assunto>/`, junto com as texturas `.png`. O Git LFS cuida dos dois.
2. FBX só com os objetos selecionados: a malha e as colisões `UCX_`. O FBX não vai para o Git, porque sai do `.blend`.
3. Triangule no Blender quando a silhueta depender disso.

| Opção do exportador FBX | Valor |
|---|---|
| Limit to | Selected Objects |
| Object Types | Mesh |
| Scale | 1,00, com `Apply Scalings` em `All Local` |
| Forward | `-Y Forward` |
| Up | `Z Up` |
| Apply Unit | Ligado |
| Smoothing | `Face` |
| Bake Animation | Desligado |

Conferido no Blender 5.1 com a Unreal 5.7.4: 1 m vira 100 unidades, +X continua sendo a frente.

## Importação na Unreal

Arraste o FBX para o Content Browser e confira:

- **Build Nanite desligado.** A Unreal 5.7 o deixa ligado por padrão.
- **Import Materials e Import Textures desligados.** Senão, o importador cria materiais novos fora do `M_PSX`.
- Escolha uma instância do `M_PSX` para cada material da malha.
- Texturas entram à parte, pelo `.png`, com `Filter` em `Nearest`, `Mip Gen Settings` em `NoMipmaps` e `Compression` em `UserInterface2D (RGBA)`.
- Pasta de destino em `Content/TDG/`, por tipo de conteúdo; experimentos em `Content/TDG/Prototypes/`.
- Asset definitivo **não pode** referenciar nada de `Prototypes/`.

## Checklist de cada objeto

- [ ] Tamanho correto ao lado da cápsula do personagem
- [ ] Frente apontando para +X e pivô no lugar esperado
- [ ] Colisão visível e correta
- [ ] Textura nítida, sem borrão
- [ ] Sem frestas ao lado das peças vizinhas no estilo PS1, com o personagem andando
- [ ] `TerraDaGaroa.Art` passa
