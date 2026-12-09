# Zombie Cubes — PS2 / AthenaENV

Port em desenvolvimento de **Zombie Cubes Free 3.0.4** para PlayStation 2, usando o runtime C nativo do AthenaENV. A meta é preservar os recursos visuais e as regras do APK; diferenças ainda não implementadas estão em [FIDELITY.md](FIDELITY.md).

O ELF atual contempla todos os conteúdos single-player da campanha de **Zombie Cubes Free 3.0.4**: os **4 mapas completos** (**House**, **Laboratory**, **Plane** e **Casino**), seleção de mapa e dificuldade (`Easy`, `Normal`, `Hard`), **todas as 13 armas originais** (normais e melhoradas no Up-A-Grade) com troca entre 2 armas, **todas as 28 skins de jogador**, **14 conquistas**, **estatísticas**, **configurações de volume**, **ajuda de controles** e salvamento no Memory Card (`session.bin` + `profile.bin`). Inclui as **4 armadilhas** + crafting + upgrades, geradores, **SuitUpMachine**, os **3 Boosters**, minigames (**Key**, **Padlock**, **Bookshelf/BlueBook**, **Flappy Circle**, **Plane Note**, **Casino Elevator**), **fusíveis/teletransportes**, os chefes **`BigZombieCube`** (House) e **`ZombieAssKicker3000`** (Lab/Casino), HUD completo, 27 efeitos sonoros SPU2 ADPCM e 6 trilhas musicais em streaming Ogg Vorbis nativo. Detalhes de fidelidade e limitações da engine estão em [FIDELITY.md](FIDELITY.md) e [MELHORIAS_ATHENAENV.md](MELHORIAS_ATHENAENV.md).

## Executar

Mantenha `zombie-cubes.elf`, `athena.ini` e `assets/` no mesmo diretório. Abra o ELF pelo wLaunchELF ou pelo PCSX2 com HostFS habilitado. Os validadores abaixo configuram um perfil privado do PCSX2 Flatpak.

| Controle | Ação atual |
| --- | --- |
| Analógico esquerdo / direcional | Movimento |
| Analógico direito | Mirar e disparar |
| R1 | Disparar na última direção de mira |
| Quadrado | Recarregar |
| L1 / Triângulo | Trocar entre as duas armas equipadas |
| X, durante a partida | Interagir com portas, caixas de armas/materiais, gerador, máquinas, estante e Up-A-Grade |
| Direcional/analógico + X, nos minigames | Mover o cursor e arrastar chave / girar cadeado / puxar livro azul |
| Círculo, nos minigames | Voltar antes de concluir |
| SELECT | Materiais e crafting; direcional + X selecionam materiais e confirmam Craft |
| Direcional / X / Círculo, ao colocar armadilha | Mover cursor / colocar / voltar |
| START | Pausar (Retomar, Salvar, Carregar, Reiniciar, Menu Principal) |
| Direcional / X / Círculo | Navegar / confirmar / voltar nos menus |

O checkpoint ocupa o diretório `mc0:/ZOMBIECUBES`. A ausência de cartão, falta de espaço ou dados inválidos gera erro, sem formatar o cartão. O menu agora grava jogador e mundo juntos em `session.bin`, incluindo inimigos, caminhos, slime, onda e RNG, com checksum e substituição atômica. O formato será ampliado junto com os sistemas restantes do jogo.

Os ícones de lista/cópia usam `Idle.obj` e `Idle texture.bmp`; o de exclusão usa `Delete.obj` e `Delete Texture.bmp`. A conversão preserva a geometria, ajusta a orientação para o Browser e mantém os olhos apenas na cabeça. Os arquivos fornecidos permanecem intactos.

## Compilar

Use um checkout AthenaENV dedicado, Node.js, Python/Pillow, FFmpeg, compilador C no host e a imagem Docker `athenaenv-build:latest`, como nos ports vizinhos.

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh
```

O script configura os módulos e compila com `RUNTIME=native`. Não modifica o checkout de referência. A lista efetiva de módulos e as mensagens do compilador ficam em `analysis/build.log` quando a saída é redirecionada para esse arquivo.

## Validar

```sh
tools/test_host.sh
```

Na primeira validação, prepare o cartão privado com o ELF dedicado de teste. Depois execute o validador do jogo e o Browser:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --memcard-test
python3 tools/validate_pcsx2.py --memcard-test
python3 tools/validate_pcsx2.py --combat
python3 tools/validate_icons_pcsx2.py
```

As capturas dos validadores são geradas pela tecla F8 do PCSX2 e copiadas de `Snapshots` para o diretório de evidências. Cada execução registra a origem em `captures.json`; ausência de imagem interna legível faz a validação falhar.

Esses testes usam exclusivamente `.validation/profile/PCSX2/memorycards/zombiecubes-test.ps2`. A formatação só existe no ELF de teste, exige o marcador temporário criado pelo validador e ocorre apenas em cartão não formatado. O executável do jogo não possui fluxo de formatação. As capturas dos ícones exigem inspeção visual.

## Estrutura

- `native/`: aplicação C e dados gerados do mapa/fonte.
- `tools/`: conversores, build e validadores.
- `reference/assets/`: recursos extraídos do APK, preservados como referência.
- `analysis/java/`: classes recuperadas com JADX; código decompilado pode conter falhas.
- `analysis/`: evidências, relatórios e capturas do PCSX2.

Jogo e recursos originais: Mayo Games. AthenaENV: seus respectivos autores. Este trabalho local ainda não foi empacotado como distribuição pública.

Para validar visualmente o minigame da chave com uma fixture separada da partida normal:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --key-test
python3 tools/validate_pcsx2.py --key-test
```

Fixture visual do cadeado (combinação conhecida apenas no executável de teste):

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --lock-test
python3 tools/validate_pcsx2.py --lock-test
```

Fixture das escadas e da transição entre os andares de House:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --stairs-test
python3 tools/validate_pcsx2.py --stairs-test
```

Fixture dos sete drops, coleta de munição, invencibilidade e colete:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --power-test
python3 tools/validate_pcsx2.py --power-test
```

Fixture das paredes rachadas: X acerta o vermelho congelado para verificar a explosão e a alteração persistente do mapa.

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --wall-test
python3 tools/validate_pcsx2.py --wall-test
```

Regras e limites desta integração: [analysis/cracked-walls.md](analysis/cracked-walls.md).

Fixture dos avisos de inimigos nas bordas, com oito variantes e limites assimétricos originais:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --warning-test
python3 tools/validate_pcsx2.py --warning-test
```

Regras recuperadas e cobertura: [analysis/enemy-warnings.md](analysis/enemy-warnings.md).

Fixture dos sons de mordida e explosão, com validação dos canais nativos e atenuação por distância:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --audio-test
python3 tools/validate_pcsx2.py --audio-test
```

Fontes e limites de validação: [analysis/combat-audio.md](analysis/combat-audio.md). A precisão do ganho disponível na engine está descrita em [MELHORIAS_ATHENAENV.md](MELHORIAS_ATHENAENV.md).

Fixture de travessia física de porta aberta e parede destruída, incluindo tentativa bloqueada antes de abrir e retorno pela abertura:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --traversal-test
python3 tools/validate_pcsx2.py --traversal-test
```

Causa da correção e cobertura: [analysis/physical-traversal.md](analysis/physical-traversal.md).

Fixture dos números de dano: X aplica três acertos e segura o pico da animação; outro X libera o desaparecimento.

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --damage-test
python3 tools/validate_pcsx2.py --damage-test
```

Regras, fonte recuperada e limites: [analysis/damage-numbers.md](analysis/damage-numbers.md).

Fixture do feedback visual de dano do jogador e dos sprites da pistola por HP:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --player-test
python3 tools/validate_pcsx2.py --player-test
```

Detalhes e pendências: [analysis/player-hit-visuals.md](analysis/player-hit-visuals.md).

Fixture das regras da pistola, incluindo velocidade ao atirar, origem do projétil e reserva preservada na recarga:

```sh
python3 tools/verify_pistol_reference.py
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --pistol-test
python3 tools/validate_pcsx2.py --pistol-test
```

Evidência e correções: [analysis/pistol-rules.md](analysis/pistol-rules.md).

Fixture da ordem dos projéteis e consulta de uma parede aberta pelo tiro anterior no mesmo passo:

```sh
python3 tools/verify_projectile_reference.py
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --projectile-test
python3 tools/validate_pcsx2.py --projectile-test
```

Cobertura e pendências: [analysis/projectile-collisions.md](analysis/projectile-collisions.md). O registro atual é versão 9, com carga de checkpoints e sessões da versão 8; versões anteriores à 8 ainda não têm migração.

Fixture da fumaça de impacto, com save/load enquanto o efeito está ativo:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --smoke-test
python3 tools/validate_pcsx2.py --smoke-test
```

X produz o impacto e mantém um frame para inspeção; outro X libera a animação. Fonte, comportamento transitório e migração 8→9: [analysis/projectile-smoke.md](analysis/projectile-smoke.md).

Fixture do gore e som de acerto, com dois inimigos sobrepostos atingidos pelo mesmo projétil:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --gore-test
python3 tools/validate_pcsx2.py --gore-test
```

X produz os acertos e segura um quadro do efeito; outro X libera o desaparecimento. Fontes e correção da iteração: [analysis/shot-impact.md](analysis/shot-impact.md).

Mãos livres e alternância de visibilidade da pistola: [analysis/player-free-hands.md](analysis/player-free-hands.md). O validador principal captura a pistola com o botão mantido e as mãos após soltá-lo, usando F8.

Fixture das mortes comum/explosiva, cinzas e atualização do mundo após a morte:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --death-test
python3 tools/validate_pcsx2.py --death-test
```

Regras, evidências e pendências do fim de jogo: [analysis/player-death.md](analysis/player-death.md).

O fim de jogo usa o banner original com fades e remove a partida salva. Após o escurecimento, X inicia outra partida. Resultados, XP e menu principal ainda pendentes: [analysis/game-over-ui.md](analysis/game-over-ui.md).

Fixture da barra de recarga original, com progresso restaurado pelo Memory Card e ajuste de Speed Boost:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --reload-hud-test
python3 tools/validate_pcsx2.py --reload-hud-test
```

Regras, evidência de blending do APK e validação: [analysis/reload-hud.md](analysis/reload-hud.md).

Fixture do núcleo dos barris explosivos, com cadeia, tiro real e restauração durante explosão:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --barrel-test
python3 tools/validate_pcsx2.py --barrel-test
```

O crafting e a colocação do barril já estão disponíveis via SELECT. Escopo do núcleo de combate: [analysis/explosive-barrels.md](analysis/explosive-barrels.md).

Fixture da coleta de materiais, crafting e colocação do barril:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --craft-test
python3 tools/validate_pcsx2.py --craft-test
```

Receitas, controles e limites: [analysis/crafting.md](analysis/crafting.md).

Pregos e óleo também podem ser colocados no menu SELECT: na linha Place, esquerda/direita alterna Nails, Oil, Barrel e Mine.

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --floor-trap-test
python3 tools/validate_pcsx2.py --floor-trap-test
```

Regras e evidências: [analysis/floor-traps.md](analysis/floor-traps.md).

Mina com temporizador e atração dos inimigos:

```sh
ATHENA_CHECKOUT=/caminho/athena-build NODE=/caminho/node tools/build.sh --mine-test
python3 tools/validate_pcsx2.py --mine-test
```

Regras e evidências: [analysis/mines.md](analysis/mines.md).
