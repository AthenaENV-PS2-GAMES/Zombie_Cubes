# Prompt: Implementar Melhorias no AthenaENV (Áudio SPU2 de Alta Precisão + Blend/Render-to-Texture 2D)

Você é um engenheiro de sistemas trabalhando no repositório **AthenaENV** (PlayStation 2 / PS2SDK / gsKit / audsrv). Sua tarefa é implementar as duas melhorias de engine levantadas durante o port nativo de *Zombie Cubes* e documentadas em `MELHORIAS_ATHENAENV.md`, preservando **100% de compatibilidade retroativa** com as APIs C e QuickJS existentes.

---

## Contexto

Durante o port de jogos 2D originalmente baseados em LibGDX/Box2DLight para o PS2 usando módulos nativos do AthenaENV, foram identificadas duas lacunas na API pública:

1. **Resolução de volume em efeitos sonoros (`sound`)**: `athena_sfx_set_volume(AthenaSfx *, int)` e `athena_sfx_set_channel_levels` aceitam apenas inteiros de `0` a `100` (passo de 1%), causando perda de precisão em atenuações contínuas por distância calculadas em `float` (ex.: `max(0, 0.75 - dist/2000)` e `max(0, 0.25 - dist/2000)`).
2. **Modos de blend 2D e render-to-texture (`graphics` / `image` / `draw`)**: a API pública C atual renderiza apenas no framebuffer principal com alpha blending padrão, sem expor controle explícito da equação de blend do GS (aditivo / multiplicativo) nem um alvo de renderização offscreen em VRAM (lightmap 2D) necessário para reproduzir iluminação ambiente e halos radiais de luz (`PointLight` / `RayHandler`).

---

## Escopo das Implementações

### 1. Ganho de efeitos sonoros com precisão superior a 1% (`src/modules/sound/`)

**Arquivos de referência a inspecionar antes de editar:**
- `src/modules/sound/include/athena/sound.h`
- `src/modules/sound/native/sound_sfx.c`
- `src/modules/sound/quickjs/` (bindings correspondentes, se aplicável)

**Requisitos:**
- Manter `athena_sfx_set_volume(AthenaSfx *, int)` e `athena_sfx_set_channel_levels(...)` totalmente compatíveis.
- Adicionar extensão de API C para ganho em `float` (`0.0f` a `1.0f`, com clamping seguro) — por exemplo:
  - `void athena_sfx_set_volume_f(AthenaSfx *sfx, float gain);`
  - `void athena_sfx_set_channel_levels_f(int channel, float left, float right);`
  - (Opcional) `int athena_sfx_play_ex(AthenaSfx *sfx, int channel, float gain, float pan);` para disparar vozes simultâneas do mesmo sample com ganhos independentes sem corrida de estado no objeto `AthenaSfx`.
- Mapear o ganho diretamente para a resolução nativa efetiva do backend SPU2/`audsrv` (evitando arredondamento intermediário para `0..100`).
- Garantir que múltiplas vozes simultâneas tocando o mesmo `AthenaSfx` mantenham níveis independentes por canal.
- Expor os novos métodos de forma idiomática no módulo QuickJS correspondente, seguindo o padrão do repositório.

---

### 2. Modos de blend 2D e Render-to-Texture (`src/modules/graphics/`, `src/modules/image/`, `src/modules/draw/`)

**Arquivos de referência a inspecionar antes de editar:**
- `src/modules/graphics/include/athena/graphics.h`
- `src/modules/graphics/include/athena/graphics/view.h`
- `src/modules/image/include/athena/image.h`
- `src/modules/draw/include/athena/draw.h`
- Implementações nativas correspondentes (`gsKit` / `owl_draw.c` / `image_*.c`)

**Requisitos — Parte A: Modos de blend 2D por draw call / estado**
- Expor na API pública C um enum de modos de blend 2D do GS, por exemplo:
  - `ATHENA_BLEND_ALPHA` (padrão atual: `Cs*As + Cd*(1-As)`)
  - `ATHENA_BLEND_ADDITIVE` (`Cs*As + Cd`, para halos de luz, flashes de disparo e explosões)
  - `ATHENA_BLEND_MULTIPLY` (`Cs*Cd` / modulação para compor lightmaps de escuridão ambiente sobre a cena)
  - `ATHENA_BLEND_REPLACE` (sem blend / cópia direta)
- Fornecer funções públicas claras para definir/consultar o modo de blend ativo no pipeline 2D (ex.: `athena_graphics_set_blend_mode(AthenaBlendMode mode)` / `athena_graphics_get_blend_mode(void)`), garantindo que o estado padrão seja restaurado corretamente entre frames/flips e respeitado por `athena_image_draw`, `athena_image_draw_list`, `athena_image_draw_nine_patch` e `draw_sprite`.
- Configurar o registrador `GS_ALPHA_1` (equação `(A - B) * C >> 7 + D`) de acordo com as especificações oficiais do PlayStation 2 GS, documentando as fórmulas de cada modo no header.

**Requisitos — Parte B: Render-to-Texture (superfície auxiliar offscreen em VRAM)**
- Expor uma abstração leve de superfície renderizável em VRAM (ex.: `AthenaRenderTarget` ou `AthenaImage` marcada como render target), com dimensões potência de dois (ex.: `256×256` ou `512×256`, adequadas para lightmap 2D de baixo custo em VRAM):
  - Criação/destruição com controle explícito de alocação em VRAM e tratamento de falha sem crash quando a VRAM estiver cheia.
  - `athena_graphics_set_render_target(AthenaRenderTarget *rt)` (`NULL` restaura o framebuffer principal), atualizando `FRAME_1`, `SCISSOR_1` e `XYOFFSET_1` de forma segura.
  - Função para limpar o render target com uma cor ambiente (`athena_graphics_clear_target(Color color)`).
  - Possibilidade de desenhar o render target resultante sobre o framebuffer principal como textura usando `athena_image_draw(...)` combinado com `ATHENA_BLEND_MULTIPLY` ou `ATHENA_BLEND_ADDITIVE`.
- Garantir que `athena_view_set_clip` (scissor de hardware) continue funcionando normalmente ao retornar ao framebuffer principal.
- Documentar o consumo aproximado de VRAM e boas práticas de uso no header.

---

## Restrições e Padrões

1. **Zero breaking changes**: todos os projetos e módulos existentes devem continuar compilando e executando sem alterações.
2. **Sem contornos fora da arquitetura**: seguir exatamente o sistema de módulos, registro (`module.json` / `catalog.json`), convenções de nomes e build do AthenaENV.
3. **Sem vazamento de VRAM ou RAM**: validar ciclos de criação/destruição de render targets e streams/SFX.
4. **Performance de hardware real (PS2)**: minimizar trocas de estado/contexto do GS e evitar stalls desnecessários de cache/DMA.

---

## Critérios de Aceitação e Verificação

1. **Compilação limpa**: build completo do AthenaENV (C nativo e QuickJS) sem novos warnings.
2. **Validação de Áudio**:
   - Teste demonstrando dois ganhos próximos que antes arredondavam para o mesmo inteiro `0..100` (ex.: `0.252f` vs `0.258f`) produzindo níveis distintos no backend.
   - Teste tocando o mesmo `AthenaSfx` simultaneamente em dois canais com ganhos diferentes (`0.8f` e `0.2f`) mantendo níveis independentes.
3. **Validação de Blend e Render-to-Texture (PCSX2 com captura F8)**:
   - Cena de teste renderizando:
     1. Um fundo/tilemap no framebuffer principal;
     2. Um lightmap offscreen (`256×256` em VRAM) limpo com cor ambiente escura e preenchido com halos radiais usando `ATHENA_BLEND_ADDITIVE`;
     3. Composição final do lightmap sobre o framebuffer principal usando `ATHENA_BLEND_MULTIPLY`, comprovando visualmente o recorte de luzes sobre o cenário;
     4. Verificação de que `athena_view_set_clip` e a UI subsequente continuam corretos após restaurar o framebuffer principal e `ATHENA_BLEND_ALPHA`.
4. **Relatório final**:
   - Listar arquivos alterados, novas assinaturas públicas de API C/QuickJS, fórmulas de registrador `GS_ALPHA_1` usadas, consumo de VRAM do render target e evidências dos testes executados.
