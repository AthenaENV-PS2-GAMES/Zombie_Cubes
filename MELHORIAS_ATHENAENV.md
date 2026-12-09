# Melhorias desejáveis no AthenaENV

## Ganho de efeitos sonoros com precisão superior a 1%

A API nativa `athena_sfx_set_volume(AthenaSfx *, int)` e a API por canal `athena_sfx_set_channel_levels` recebem volume inteiro de 0 a 100. Verificado em `src/modules/sound/include/athena/sound.h` e `src/modules/sound/native/sound_sfx.c` do checkout AthenaENV utilizado pelo port.

Zombie Cubes calcula o ganho da explosão como `max(0, 0.75 - distancia/2000)` em float. O bipe da mina também usa ganho float: `max(0, 0.25 - distancia/2000)`. O port mantém essas fórmulas na simulação e arredonda apenas ao chamar a API nativa. A diferença máxima introduzida nessa etapa é de 0,005 de ganho linear (meio ponto percentual). Não se trata de mudança intencional na regra do jogo.

Uma extensão opcional da API para ganho float ou inteiro com maior resolução, convertida para a resolução efetiva do mixer/SPU2 no backend, permitiria preservar melhor essa atenuação. As APIs atuais devem permanecer compatíveis. A verificação deve comparar dois ganhos próximos hoje arredondados ao mesmo percentual e garantir que vozes simultâneas do mesmo sample mantenham níveis independentes.

Isso não bloqueia os efeitos atuais: o port usa o encoder ADPCM e o mixer nativos, sem criar um mixer próprio.

## Iluminação 2D / blend multiplicativo e render-to-texture no módulo `image`/`draw`

Zombie Cubes utiliza `box2dLight.RayHandler` e `PointLight` (LibGDX) para aplicar escuridão ambiente sobre o mapa e recortar halos radiais coloridos em torno do jogador, disparos, explosões, máquinas e inimigos.

Verificado em `src/modules/image/include/athena/image.h` e `src/modules/draw/include/athena/draw.h` do checkout AthenaENV utilizado pelo port: a API pública C atual expõe desenho de sprites/triângulos/primitivas sobre o framebuffer principal com alpha blending padrão e `eColorFunctions` de textura, mas não expõe um alvo de renderização offscreen (lightmap render-to-texture) nem um controle explícito de equação de blend do GS (por exemplo, blend multiplicativo/aditivo configurável por draw call) para compor um lightmap 2D sem contornar a API pública do AthenaENV.

Uma extensão opcional em `athena/graphics.h` ou `athena/image.h` para selecionar modos de blend 2D (padrão, aditivo, multiplicativo) e/ou renderizar em uma superfície auxiliar em VRAM permitiria reproduzir os halos de luz e flashes de disparo/explosão do original com baixo custo no GS. Outros sistemas pendentes do jogo (mapas Lab, Plane e Casino, skins e multiplayer) não são limitações da engine.
