# Arquitetura implementada

**Português (Brasil)** · [English](en/architecture.md)

O núcleo de recompilação/runtime e o host nativo abaixo pertencem ao PS2 Web
Recomp; o núcleo portátil de utilitários pertence ao REA Launcher SDK.
PS2 Reloaded fornece a integração Rust e adaptações gerais sobre essa base.
[Autoria, componentes e responsabilidades](credits.md).

```mermaid
flowchart TD
  CLI[CLI Rust] --> SDK[REA Launcher SDK: hashes, paths, locks, atomic writes, logs]
  CLI --> Manifest[Manifest TOML por jogo]
  CLI --> Bridge[Runtime bridge]
  Bridge --> Inspect[Leitor ISO upstream com validação de limites]
  Bridge --> Port[port.sh upstream em staging privado]
  Port --> EE[eerecomp: R5900 para C++]
  Port --> VU[vurecomp: microprogramas capturados]
  EE --> Native[Clang: ps2run ARM64]
  VU --> Native
  Native --> Existing[Runtime existente: EE, VU, DMA, IOP, GS, SPU2]
  Existing --> Host[SDL2 e wgpu-native / Metal]
```

Há três crates: `game-manifest` contém conhecimento do jogo, `runtime-bridge`
prepara e executa ferramentas/processos, `launcher` fornece a CLI. Não há FFI
para uma ABI de CPU nova: o contrato com o runtime é a interface de processo
já existente. Na CLI Rust, o FFI local limita-se ao sinal POSIX ao grupo de
processos criado pelo adaptador, usado para cancelamento. Win32 e egui não
entram no build.

`inspect` usa a classe `Image` de `scripts/disc.py` do upstream, com um pequeno
adaptador de leitura limitada e resposta JSON. Não existe um segundo parser
ISO9660. Rust usa `rea_launcher::identify` para o hash completo da ISO e
`fsx`, `paths`, `instance` e `log` para as responsabilidades já cobertas.

Cada build usa staging privado com fontes fixadas e adaptações gerais de
portabilidade, GS, áudio, input e persistência. A ponte valida preimage e
resultado de cada edição, preserva o checkout upstream e reutiliza a mesma
preparação em build, VU incremental e refresh. O [mapa de adaptações](CONTRIBUTIONS.md)
identifica as responsabilidades; lógica/assets do jogo permanecem originais.

O pipeline upstream faz extração, descoberta de entradas indiretas, módulos
SNR2/XFF2, overlays e compilação VU. Python e Bash são dependências de
build/análise. O executável final é nativo, com C++/WGSL da base; Rust
coordena o processo.

O host macOS tem uma ponte Objective-C++ pequena para receber o ciclo de
vida AppKit e preservar os callbacks SDL. Ela publica disponibilidade ao
renderer existente; [áudio/cadência](audio-timing.md) descreve o contrato.

O receipt v1 guarda hashes ISO/ELF/runner, revisões SDK/runtime, SO, CPU,
caminhos e motivo da última exploração. Ele só é instalado atomicamente após
um build bem-sucedido. Um build que falha mantém o receipt anterior e os logs.
`verify` recalcula hashes e lê o cabeçalho Mach-O/ELF para conferir a CPU.

Saves ficam fora do staging, indexados por jogo e SHA-256 do ELF. Cada jogo
tem um lock compartilhado por build/run; o processo pai aguarda e recolhe o
runner. `run` é headless somente com um limite explícito de frames. Nenhum
worker detached é usado pelo adaptador. Os formatos/caminhos ainda são de
desenvolvimento; mudanças após uma release exigirão migração testada.

GoW I e II compartilham PS2 Web Recomp → wgpu → Metal. Código recompilado,
receipts, locks e cards são próprios de cada título; correções gerais do
runtime são compartilhadas. [Compatibilidade](compatibility.md).

## Resolução e responsabilidade de cada camada

Rust coordena configuração, validação e execução. O backend GS/wgpu faz
rasterização, amostragem e apresentação. A escala interna `PS2_SCALE` 1–3 é
escolhida ao iniciar e não exige recompilar o jogo; a CLI padrão usa 1×.
Escala interna, tamanho da janela e HiDPI são configurações distintas.
4K requer ampliar/validar o backend e medir frame time, imagem e áudio;
configuração Rust expõe somente opções já suportadas e validadas.

O resultado AOT fica salvo por build/revisão. `run` verifica e carrega esse
executável. `build` traduz/compila; `compile-vu` amplia cobertura e
`refresh-runtime` recompila dependências invalidadas e relinka. Hashes,
carregamento e criação de pipelines GPU têm custo de inicialização próprio.
[Renderização](rendering.md) · [Áudio/cadência](audio-timing.md).

O cache do recompilador é separado do bootstrap. Uma revisão derivada do pin
e da adaptação de codegen acompanha os fontes gerados; refresh refaz EE
somente quando essa revisão muda. Regeneração reutiliza ELF/entries originais,
mantém fontes VU e grava apenas conteúdo alterado. Falhas preservam runner e
receipt anteriores; o próximo link não confia no timestamp do binário restaurado.
