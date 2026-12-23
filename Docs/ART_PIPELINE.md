# Pipeline de arte

**Estado:** proposta inicial para que a produção de props comece com nomes e escala consistentes. Nada aqui foi validado com um asset real. O primeiro prop importado deve confirmar ou corrigir este documento.

## Nomes

Sem acentos, espaços ou cedilha. Prefixo indica o tipo; sufixo numérico indica variação.

| Tipo | Padrão | Exemplo |
|---|---|---|
| Malha estática | `SM_Nome_01` | `SM_Telefone_01` |
| Malha esquelética | `SK_Nome` | `SK_Protagonista` |
| Material | `M_Nome` | `M_PropBase` |
| Instância de material | `MI_Nome` | `MI_Telefone` |
| Textura | `T_Nome_Sufixo` | `T_Telefone_D` |
| Animação | `A_Personagem_Acao` | `A_Protagonista_Andar` |
| Blueprint | `BP_Nome` | `BP_Telefone` |
| Som | `S_Nome` | `S_PortaRange` |

Sufixos de textura: `_D` cor, `_N` normal, `_E` emissivo, `_M` máscara.

## Escala e orientação

- Unreal: 1 unidade = 1 cm. No Blender, unidade métrica com escala 1,0, modelando em metros reais.
- Referências: personagem com cerca de 1,75 m; porta com 2,10 × 0,90 m; pé-direito interno de 2,70 m.
- Na Unreal, a frente do objeto é **+X** e o topo é **+Z**.
- Aplique rotação e escala no Blender (Ctrl+A) antes de exportar.

## Pivôs

| Objeto | Pivô |
|---|---|
| Prop de chão | Centro da base |
| Prop de parede | Centro da face que encosta na parede |
| Porta | Eixo da dobradiça, na base |
| Peça modular | Canto inferior, alinhado à grade |

## Colisão

- Formas simples criadas no Blender com o prefixo `UCX_` e o nome exato da malha: `UCX_SM_Telefone_01`.
- Prop pequeno e decorativo pode ficar sem colisão. Evite colisão complexa por polígono.

## Texturas

| Regra | Valor inicial | Estado |
|---|---|---|
| Resolução | 64 a 256 px, em potência de dois | A validar na cena de referência |
| Filtro | Nearest | A validar |
| Mipmaps | Desligados, se não houver cintilação | A validar |
| Compressão | Sem compressão de blocos em texturas muito pequenas | A validar |
| Texel density e paleta | n/a | **Aguardando decisão da equipe** |

## Materiais

Poucos materiais-base com instâncias. Dithering, redução de cores e pixelização pertencem ao pós-processamento e não devem ser pintados na textura. Transparência só quando necessária, por custo e por problemas de ordenação.

## Iluminação

A luz é dinâmica, sem lightmaps ([D-006](DECISIONS.md)).

- Cada luz com sombra pode alcançar até três outras. Passou disso, a engine desliga a sombra de alguma e avisa em vermelho na tela. Desligue `Cast Shadows` nas de preenchimento.
- Limite o raio de cada luz (`Attenuation Radius`) ao ambiente dela.
- Não há reflexo em tempo real: evite materiais que dependam de espelhar a cena.

## Exportação do Blender

1. Um arquivo `.blend` por asset ou família de assets.
2. FBX apenas com os objetos selecionados: malha e colisões `UCX_`.
3. Triangulação controlada no Blender quando a silhueta depender dela.
4. Ajustes de eixo e escala do exportador: **a registrar aqui após o primeiro teste**.

## Importação na Unreal

- Nanite desligado.
- Pasta de destino em `Content/TDG/`, por tipo de conteúdo; experimentos em `Content/TDG/Prototypes/`.
- Asset definitivo **não pode** referenciar nada de `Prototypes/`.
- Confira escala ao lado do personagem, pivô, colisão e filtro da textura.

## Checklist do primeiro prop

- [ ] Tamanho correto ao lado da cápsula do personagem
- [ ] Frente apontando para +X e pivô no lugar esperado
- [ ] Colisão visível e correta
- [ ] Textura nítida, sem borrão
- [ ] Configurações de exportação anotadas neste documento
