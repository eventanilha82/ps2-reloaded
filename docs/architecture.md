# Arquitetura implementada

**Português (Brasil)** · [English](en/architecture.md)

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
já existente. O único FFI local é o sinal POSIX ao grupo de processos criado
pelo adaptador, usado para cancelamento. Win32 e egui não entram no build.

`inspect` usa a classe `Image` de `scripts/disc.py` do upstream, com um pequeno
adaptador de leitura limitada e resposta JSON. Não existe um segundo parser
ISO9660. Rust usa `rea_launcher::identify` para o hash completo da ISO e
`fsx`, `paths`, `instance` e `log` para as responsabilidades já cobertas.

Cada build ganha um staging novo. Fontes do runtime são referenciadas por
links locais, com três adaptações reproduzíveis: Bash 3.2, VERBATIM na geração
de shaders e unwind no syscall Exit. `CONTRIBUTIONS.md` registra os preimages,
motivos e regressões. A revisão upstream permanece limpa e é conferida antes
de cada build. Não há patches de jogo.

O script upstream continua responsável por extração, entradas indiretas,
módulos SNR2/XFF2, overlays e compilação VU. Copiar essa lógica para Rust
introduziria duas versões do pipeline. O pedido explícito de reuso prevalece
sobre a receita genérica do SDK que evita Python no build: por enquanto Python
3 e Bash são dependências de build/análise, e o jogo recompilado executa como
processo nativo. Não há Emscripten, PCSX2 ou Wine na execução final.

O receipt v1 guarda hashes ISO/ELF/runner, revisões SDK/runtime, SO, CPU,
caminhos e motivo da última exploração. Ele só é instalado atomicamente após
um build bem-sucedido. Um build que falha mantém o receipt anterior e os logs.
`verify` recalcula hashes e lê o cabeçalho Mach-O/ELF para conferir a CPU.

Saves ficam fora do staging, indexados por jogo e SHA-256 do ELF. Cada jogo
tem um lock compartilhado por build/run; o processo pai aguarda e recolhe o
runner. `run` é headless somente com um limite explícito de frames. Nenhum
worker detached é usado pelo adaptador. Os formatos/caminhos ainda são de
desenvolvimento; mudanças após uma release exigirão migração testada.

O adaptador de gameplay KIexster permanece separado e pendente. O comando
`probe-runtime gow1` arquiva suas fontes fixadas, reproduz a pilha de patches
em área privada e compila somente o contexto GS upstream. O gate reproduziu
o bloqueio EGL/GLSL no Mac; [M4](gow1-m4.md). Seu runtime GPL e ABI não são
equivalentes ao PS2 Web MIT. O manifest continua recusando o build do jogo.
Linux/Windows e empacotamento são etapas futuras.

## Resolução e responsabilidade de cada camada

Rust coordena configuração, validação e execução. O núcleo do SDK possui
`cfg::parse_resolution`, `cfg::spec::Kind::Size` e helpers de display; a UI
opcional oferece opções comuns de 1080p/1440p/4K. Isso pode ser adaptado a
perfis gráficos validados do PS2, com o backend existente responsável por
rasterizar, amostrar texturas e apresentar a imagem. Essa UI ainda não foi
integrada ao launcher macOS atual.

PCSX2 é referência para escala interna e para métricas distintas de FPS do
jogo, VPS e velocidade. Sua documentação separa custos de readback, uploads,
cópias, passes e draws. Esses conceitos orientarão a medição do GS existente;
PCSX2 permanece referência, sem adoção como runtime final.

O runtime já implementa escala interna 1–3 por `PS2_SCALE`; a escolha é feita
ao iniciar e não exige recompilar o C++ do jogo. A CLI normal mantém 1×.
O teste privado 2× melhorou o tutorial, porém perdeu desempenho e estabilidade
de áudio, logo não foi promovido a padrão. O alvo 4K exige otimização e
ampliação validada dos limites do backend, além de seleção e persistência
dessas opções em Rust.

O resultado AOT fica salvo por build/revisão. `run` verifica e carrega esse
executável; a compilação do jogo ocorre em `build` ou incrementalmente em
`compile-vu`. O wrapper de desenvolvimento chama Cargo, que reutiliza os
artefatos Rust sem alterações. Hashes, carregamento e criação de pipelines
GPU continuam tendo custo de inicialização próprio.

Fontes: [SDK fixado: UI](https://github.com/akitaonrails/rea-launcher-sdk/blob/ff00ab96b04789c6b92a2a54c75ad58315da1f2c/crates/rea-launcher-ui/README.md),
[SDK fixado: configuração](https://github.com/akitaonrails/rea-launcher-sdk/blob/ff00ab96b04789c6b92a2a54c75ad58315da1f2c/crates/rea-launcher/src/cfg.rs) e
[métricas oficiais PCSX2](https://pcsx2.net/docs/troubleshooting/performance/).

