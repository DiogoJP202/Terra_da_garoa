# Pipeline de arte

**Estado:** o caminho do Blender à Unreal foi percorrido com 13 objetos provisórios da rua de teste ([D-017](DECISIONS.md)) e com um boneco animado provisório ([D-027](DECISIONS.md#d-027-o-passo-manda-na-animação-e-no-ruído)). Escala, eixos, colisão, filtro das texturas, esqueleto e animação estão confirmados. Ainda falta passar por ele um trabalho feito por artista, e a equipe precisa aprovar paleta, densidade de textura e resolução da imagem.

**Exemplos prontos.** De objeto, a rua: fontes em `Art/Street/`, importados em `Content/TDG/Prototypes/Street/`. De personagem, o boneco: `Art/Dummy/Dummy.blend` e `Content/TDG/Prototypes/Dummy/`.

**O que o computador confere sozinho.** O teste `TerraDaGaroa.Art` reprova nome fora do padrão, textura grande, filtrada, com mipmaps ou fora de potência de dois, malha com Nanite, asset definitivo que dependa de `Prototypes/`, mapa sem estilo visual e personagem com escala, frente, faces, material ou caminhada errados. Rode `.\Scripts\Invoke-Tests.ps1 -Filter TerraDaGaroa.Art` depois de importar.

## Nomes

Em inglês, como o resto dos identificadores, sem acentos, espaços ou cedilha. Prefixo indica o tipo; sufixo numérico indica variação.

| Tipo | Padrão | Exemplo |
|---|---|---|
| Malha estática | `SM_Nome_01` | `SM_Phone_01` |
| Malha esquelética | `SK_Nome` | `SK_Protagonist` |
| Esqueleto | `SKEL_Nome` | `SKEL_Protagonist` |
| Material | `M_Nome` | `M_PSX` |
| Instância de material | `MI_Nome` | `MI_Phone` |
| Textura | `T_Nome_Sufixo` | `T_Phone_D` |
| Animação | `A_Personagem_Acao` | `A_Protagonist_Walk` |
| Mistura de animações (Blend Space) | `BS_Personagem_Uso` | `BS_Protagonist_Gait` |
| Animation Blueprint | `ABP_Nome` | `ABP_Protagonist` |
| Blueprint | `BP_Nome` | `BP_Phone` |
| Som | `S_Nome` | `S_DoorCreak` |
| Tela | `WBP_Nome` | `WBP_Inventory` |
| Ficha de item, papel ou receita, com nome único no projeto todo | `DA_Item_Nome`, `DA_Doc_Nome`, `DA_Recipe_Nome` | `DA_Item_KeyArchive` |

Sufixos de textura: `_D` cor, `_N` normal, `_E` emissivo, `_M` máscara.

## Escala e orientação

Vale para objetos. Personagem tem outra unidade e outra frente: veja [Personagens](#personagens).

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

**Folga nas emendas:** quando várias áreas dividem a mesma textura, como camisa e cabelo, deixe a borda de cada área UV meio pixel para dentro. Na borda exata, a emenda pega a cor da vizinha: o boneco tinha uma linha preta que piscava nas costas ao andar. O `TerraDaGaroa.Art` não percebe isso.

**Grão fraco na roupa:** no escuro, a redução de cores transforma cada ponto mais escuro em uma bolinha preta. A calça do boneco ficou lisa por isso.

## Materiais

O material-base dos objetos é `M_PSX`, em `Content/TDG/Materials/`. Crie uma instância (`MI_`) por superfície e mexa nos parâmetros. **Material novo do zero não treme nem distorce**, e fica fora do estilo.

| Parâmetro | Uso |
|---|---|
| `Texture`, `Tint` | Textura de cor e tom que a multiplica. Duas casas usam a mesma parede com tons diferentes |
| `Glow` | Brilho próprio: janela acesa, lâmpada |
| `Roughness`, `Specular` | Brilho das luzes. Chão molhado usa 0,24 e 0,7; superfície seca, o padrão |
| `Opacity` | Transparência por pontos, junto com o alfa da textura. Exige trocar o `Blend Mode` da instância para `Masked` |

**Paredes, pisos e tetos feitos de caixas** usam `M_PSXWorld`. Ele tira a textura da posição no mundo, e não da malha: dá para mover ou esticar a caixa sem esticar o desenho. `MetersU` e `MetersV` dizem quantos metros a textura cobre. Ele treme como o outro, mas não distorce. Serve enquanto a planta muda ([D-036](DECISIONS.md#d-036-cenário-provisório-de-caixas-vestidas)); um cômodo modelado usa `M_PSX`.

Pixel grande, redução de cores e dithering são aplicados na imagem inteira. **Não os pinte na textura.**

**Transparência** é feita por pontos, e não por mistura: custa pouco e não tem problema de ordem. Só garoa e luz de poste usam mistura, porque apenas somam luz.

**Chão molhado:** o alfa da textura do asfalto marca as poças. Por elas se vê uma cópia de cabeça para baixo do que está aceso, colocada sob o chão. Só vale para o que brilha, e a cópia precisa acompanhar o original se ele mudar de lugar.

## Iluminação

A luz é dinâmica, sem lightmaps ([D-006](DECISIONS.md)).

- Cada luz com sombra pode alcançar até três outras. Passou disso, a engine desliga a sombra de alguma e avisa em vermelho na tela. Desligue `Cast Shadows` nas de preenchimento.
- Limite o raio de cada luz (`Attenuation Radius`) ao ambiente dela.
- Luz sem sombra atravessa parede. Mantenha o raio dela curto, para não clarear o cômodo vizinho.
- Dê a cada cômodo as próprias paredes, com um lado só à vista. Uma parede dividida por dois cômodos não aceita dois acabamentos.
- Não há reflexo em tempo real: evite materiais que dependam de espelhar a cena.

## Interface

As telas (`WBP_*`) ficam em `Content/TDG/UI/` e são editadas na Unreal. As texturas e os sons delas saem de `Art/UI/`.

- **Desenhe em 640×360.** A Unreal amplia 2, 3 ou 4 vezes, e a letra não borra. Use posições inteiras.
- **Texturas** seguem as mesmas regras das outras. Os ícones de item têm fundo transparente e saem de `Art/Foundation/make_items.py`.
- **Letras:** `Font_Menu` (VT323) nos menus e `Font_Paper` (Special Elite) nos papéis. Corpo 12 é o menor que foi conferido em 720p. As licenças estão em `Art/Fonts/`, ao lado de cada letra, e precisam continuar lá.
- **Não mude o nome** de um elemento que a classe da tela procura. A Unreal recusa compilar a tela e diz qual falta.

| Uso | Cor |
|---|---|
| Fundo | `#101212` |
| Verde industrial | `#283832` |
| Metal | `#68665C` |
| Papel | `#D6C9AA` |
| Fósforo do monitor | `#8EB78A` |
| Seleção | `#CF9D58` |
| Perigo, sobre papel | `#913B35` |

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
- Antes de importar uma textura, digite no console `Interchange.FeatureFlags.Import.PNG 0`. Sem isso, o asset guarda o caminho completo da sua pasta, e o repositório é público.
- Pasta de destino em `Content/TDG/`, por tipo de conteúdo; experimentos em `Content/TDG/Prototypes/`.
- Asset definitivo **não pode** referenciar nada de `Prototypes/`.

## Personagens

Valem as mesmas regras de textura, material e exportação, menos no que está aqui. O jogador é uma cápsula de 64 cm de largura e 1,76 m de altura: o corpo é só o que se vê, não colide com nada e pode ser trocado sem mexer no controle.

### Quatro erros sem nenhum aviso

A Unreal importa todos eles sem reclamar. Quem reprova é o teste `TerraDaGaroa.Art`.

| Regra | Como fazer | Se errar |
|---|---|---|
| Personagem se modela em **centímetros** | No Blender, `Unit Scale` em 0,01: ele tem 175 unidades de altura | O osso principal chega 100 vezes maior, e o que for preso à mão também |
| A frente é **-Y** no Blender, que vira +Y na Unreal | É o lado que a vista frontal do Blender mostra, e o do manequim da Unreal | Animação feita para outro personagem só o balança |
| **Faces para fora** | No Blender, `Mesh > Normals > Recalculate Outside`. Ele mostra os dois lados de cada face, e a Unreal só o de fora. Para ver como ela, ligue `Backface Culling` em `Viewport Shading` | A peça mostra o lado de trás, visto por dentro. A primeira versão do boneco tinha a nuca no lugar do rosto |
| **Material antes da malha** | Crie a `MI_` primeiro e escolha-a na malha importada | Fica com o cinza padrão da Unreal |

### Esqueleto

- **Ossos com os nomes do manequim da Unreal:** `root`, `pelvis`, `spine_01`, `spine_02`, `neck_01`, `head` e, com `_l` e `_r` no fim, `upperarm`, `lowerarm`, `hand`, `thigh`, `calf` e `foot`. Com eles, a engine reconhece o corpo e consegue trazer animações de outros.
- **Origem no chão,** entre os pés.
- A arma fica presa ao osso `hand_r`.
- Um esqueleto serve a vários corpos: o boneco tem dois, um que dobra e um em partes rígidas.

### Animações

O jogo move o corpo e diz em que ponto do passo ele está. A animação só mostra esse ponto, por isso o pé não desliza e o passo que se ouve é o que se vê.

- **Sem sair do lugar.** A bacia termina onde começou.
- **Andar, correr e passo leve têm dois passos:** começam com o pé esquerdo encostando no chão e têm o direito encostando na metade. O nome termina em `_Walk`, `_Run` ou `_SoftStep`, que é como o teste as reconhece.
- **Passada do tamanho que o jogo usa.** Com outro tamanho, o pé desliza. A duração da animação não importa.

| Animação | Passada | No boneco |
|---|---|---|
| Passo leve | 50 cm | `A_Dummy_SoftStep`, agachado |
| Andar | 75 cm | `A_Dummy_Walk` |
| Correr | 110 cm | `A_Dummy_Run` |
| Virar parado | Troca os pés sem sair do lugar | `A_Dummy_Turn` |
| Parado | n/a | `A_Dummy_Idle`, respirando |
| Mirar | Uma pose só, com a arma reta para a frente | `A_Dummy_Aim`. O jogo gira o tronco até o laser |

De costas, o jogo toca a caminhada ao contrário. Não é preciso outra animação.

### Exportação e importação

No Blender, um FBX por corpo e um por animação. As opções são as da tabela de objetos, menos estas:

| Opção do exportador FBX | Corpo | Animação |
|---|---|---|
| Objetos selecionados | Esqueleto e malha | Só o esqueleto |
| Object Types | Armature e Mesh | Armature e Mesh |
| Add Leaf Bones | Desligado | Desligado |
| Bake Animation | Desligado | Ligado, com `NLA Strips` e `All Actions` desligados e `Simplify` em 0 |

Na Unreal, primeiro o corpo, com `Create Physics Asset` desligado. Depois as animações, com `Import Only Animations` ligado e o esqueleto do corpo escolhido.

### Checklist de cada personagem

- [ ] `TerraDaGaroa.Art` e `TerraDaGaroa.Body` passam
- [ ] Pés firmes no passo leve, andando e correndo, vistos de lado
- [ ] Nenhuma linha ou ponto piscando na roupa, visto de costas e de frente, andando no escuro
- [ ] Dá para achá-lo em cada câmera da rua e em cada cômodo. Roupa escura some: a primeira versão do boneco sumia

## Checklist de cada objeto

- [ ] Tamanho correto ao lado da cápsula do personagem
- [ ] Frente apontando para +X e pivô no lugar esperado
- [ ] Colisão visível e correta
- [ ] Textura nítida, sem borrão
- [ ] Sem frestas ao lado das peças vizinhas no estilo PS1, com o personagem andando
- [ ] `TerraDaGaroa.Art` passa
