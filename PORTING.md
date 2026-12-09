# Investigação e portabilidade

Estado atual e comandos: [README.md](README.md). Comparação por sistema e diferenças pendentes: [FIDELITY.md](FIDELITY.md). Decisão C/QuickJS: [analysis/ARCHITECTURE.md](analysis/ARCHITECTURE.md).

APK selecionado: `zombie-cubes-free-3-0-4.apk`, SHA-256 `aed201e973729fc3321d903d92a58a5b080d439e07b08617c047fd3e7eb0e0b0`.

REA `open_binary` confirmou a identidade do pacote. REA `inspect_android_package` retornou `capability_unavailable` porque a sessão não tinha `REA_JADX_MCP_JAR` configurado. O JAR mínimo 0.7.1 e Temurin JDK 21 foram instalados em `tools/`. `Recover.java` usa a API do mesmo JAR e recuperou as classes em `analysis/java/`. Esta recuperação é evidência local JADX, não uma chamada REA bem-sucedida. O APK Android não foi executado.

Os recursos originais foram extraídos para `reference/assets/`; o inventário completo está em `reference/apk-inventory.json`. Foram encontrados seis mapas TMX com tiles de 32 pixels e bibliotecas LibGDX/Box2D. Presença de bibliotecas não comprova quais caminhos de código são usados.

O ELF atual usa House e o runtime C nativo. O diretório `assets/` contém os derivados necessários à parte implementada; os recursos e os OBJ/BMP originais permanecem preservados. Não é ainda uma partida completa do jogo original.
