# PS2 Reloaded

<img src="assets/branding/ps2-reloaded.png" width="128" height="128" alt="PS2 Reloaded">

**Português (Brasil)** · [English](README.en.md)

**Seus jogos de PS2, recompilados para a sua máquina.**

A partir da sua ISO, o PS2 Reloaded prepara um executável nativo do jogo.
Nas próximas sessões, o launcher reaproveita o build e carrega o mesmo
cartão de memória. A física, as colisões, a IA e as animações seguem a
lógica original do jogo.

No Mac com Apple Silicon, *God of War* e *God of War II* já rodam com
código recompilado para ARM64 e renderização Metal. São os primeiros
jogos de referência de uma plataforma feita para receber outros títulos
pelo mesmo fluxo.

**ISO → identificação → descoberta EE/VU → build nativo → execução →
save/load → abertura pelo cache**

Rust orquestra a recompilação estática sobre o runtime PS2 Web Recomp.
Cada ISO PS2 válida recebe um perfil automático com build, cache e saves
próprios. Registramos a compatibilidade por jogo, edição e plataforma.
Um terceiro título comercial exercitará o fluxo completo na M8.
[Bancada proposta](docs/compatibility.md#bancada-de-generalização).

O runtime compartilhado fornece CPU, dispositivos, renderização, áudio,
input e persistência. As correções nos mecanismos comuns entram nos testes
de regressão dos jogos já verificados.

Reutilizamos a maior parte da base técnica necessária: recompiladores EE/VU,
runtime PS2, GS, IOP, SPU2, IPU e host nativo do **PS2 Web Recomp, de Samir
Nuri e contribuidores**. O upstream já oferece execução nativa e wgpu.
O launcher usa o núcleo portátil do **REA Launcher SDK, de AkitaOnRails e
contribuidores**; SDL2 fornece janela/input/áudio, e wgpu-native acessa Metal.
A aritmética escalar EE e os resultados DIV.S/SQRT.S/RSQRT.S reutilizam o modelo inteiro
**PS2Float, do PCSX2 Dev Team, GitHubProUser67 e contribuidores**, com licença GPL-3.0-or-later.

## O que acrescentamos

| Diferencial | Responsabilidade |
|---|---|
| CLI Rust + SDK | Identificação, preparação de builds, supervisão, integridade e caminhos persistentes |
| Build incremental | Captura/compilação VU e refresh nos perfis normal e GS direto, com receipts e recuperação após falha |
| Renderização | AA1 geral, composição PCRTC, precisão do sampler, recuperação de superfície e VSync |
| Áudio/cadência | Aritmética do mixer, transporte PCM e separação GS/UI, com ciclo de vida explícito |
| Input/cards | Prioridade do gamepad, composição de scripts e commit completo de cards com retry |
| Validação | Fixtures próprias, regressões e critérios de compatibilidade por jogo |

As melhorias atuam nos mecanismos compartilhados, preservando a lógica
original dos jogos. [Créditos e origem do código](docs/credits.md) ·
[Licenças](THIRD_PARTY.md).

## Estado

GoW I executa menu, cinematic e gameplay inicial no navio. GoW II atravessa
as vigas de Eastern Ramparts e grava no altar, além dos saves no banho e no
Palácio. O novo save carrega pelo menu no nativo e no núcleo original PCSX2.
M4 está concluído como integração funcional inicial. A homologação completa
é registrada por jogo. O DualShock 4 com Bluetooth foi validado em GoW II no
Mac. Campanha, timing e cobertura longa de áudio/renderização continuam
abertos. [Matriz de compatibilidade](docs/compatibility.md).

Plataforma validada: Apple Silicon/macOS ARM64, renderização interna padrão
1×. Escalas 2×/3× têm cobertura sintética; 4K e homologação dos jogos em
Linux/Windows são metas. [Plano mestre](docs/master-plan.md).
[Candidatos CLI para os três alvos](docs/distribution.md): geração, extração,
inventário e uso da CLI conferidos em cada host. No Linux, uma ISO própria
também é compilada e executada pelo pacote extraído, com dependências e cache
preparados ali. No Mac, um pacote GS/Metal também completa o fluxo ISO direto,
incremental e cache de GoW I em host preparado, preservando o card persistente.
[Escopo do consumidor Mac](docs/evidence/macos-native-consumer.json).
Instalação limpa, AV/FPS físicos e confiança de distribuição mantêm seus gates.
[Requisitos de CPU, GPU e sistema](docs/distribution.md#requisitos-de-cpu-gpu-e-sistema).

Prioridade gráfica: GS/Metal do PCSX2 com EE/VU AOT e host SDL/áudio PS2 Web.
A [CLI experimental](docs/development.md#build-experimental-do-runner-gs) expõe
`build-gs` e `run/verify --native-gs`, com artefatos e recursos verificados
para os dois jogos. `build-gs --iso` reutiliza a descoberta EE/VU para compilar
diretamente em Metal/macOS, Vulkan/Linux e D3D12/Windows. O fluxo público com
ISO própria passou no Mac e nas CIs nativas Linux x86_64/Lavapipe e Windows
x86_64/WARP, com descoberta EE/VU, registro, execução e retomada integral.
Linux inclui X11 virtual. Windows inclui Win32 normal e com aquecimento e
os dois mixers. GoW I e II também abrem pelos pacotes em ambientes preparados
com Metal no Mac, Vulkan/Lavapipe na VM Linux e D3D12/WARP na VM Windows.
Desempenho e dispositivos físicos mantêm homologação própria.
[Distribuição](docs/distribution.md) · [Metal/Vulkan](docs/evidence/native-iso-build.json) · [Windows](docs/evidence/windows-aot-host.json).
O build Windows exige também `--dependency-archives`.
[Pré-requisitos](docs/development.md#prova-do-host-aot-windows).
A opção `--spu2 pcsx2` liga o DSP original do PCSX2; o
mixer anterior permanece como padrão. GS/wgpu continua experimental. Adoção como padrão,
2× com foco/áudio, fidelidade completa e aceite físico dos outros alvos permanecem abertos.

## Preparação

Requer Git, Python 3.11+, Rust 1.100+, Clang C++20 com `std::format`, Objective-C++ e macOS
14.4+ para as primitivas de fila. Bootstrap prepara CMake, Ninja, SDL2 e
wgpu e as duas fontes fixadas do modelo EE dentro do workspace.
Use o Cargo wrapper para manter o cache local.

```sh
git clone https://github.com/eventanilha82/ps2-reloaded.git
cd ps2-reloaded
./scripts/bootstrap.sh
./script/build_and_run.sh
```

`build_and_run.sh` compila a CLI em release e executa `doctor`. O diagnóstico
mostra o estado das ferramentas por alvo e distingue cache atual de preparo
pendente; [estados e alcance](docs/development.md#diagnóstico-das-ferramentas).
Use `./script/build_and_run.sh --debug <comando>` para uma sessão LLDB.
Revisões e artefatos ficam fixados em [pins.toml](third_party/pins.toml) e [Cargo.lock](Cargo.lock).

## Compilar e executar

```sh
target/release/ps2-reloaded inspect "/games/jogo.iso"
target/release/ps2-reloaded build "/games/jogo.iso"
```

O resultado informa `game_id`. Substitua `GAME_ID` abaixo por esse valor;
os perfis conhecidos conservam `gow1` e `gow2`. No fluxo normal, use
`verify GAME_ID` e `run GAME_ID`.

Para o GS nativo experimental, com as ferramentas e o archive de fontes GS
fixados já preparados:

```sh
target/release/ps2-reloaded build-gs auto "$PCSX2_ARCHIVE" --iso "/games/jogo.iso"
target/release/ps2-reloaded verify GAME_ID --native-gs
target/release/ps2-reloaded run GAME_ID --native-gs
```

Use o `game_id` retornado por esse build. Rust seleciona o backend do host;
Windows exige também `--dependency-archives`. O primeiro build descobre e
compila o código; as aberturas seguintes reutilizam o AOT existente. Novos
caminhos EE/VU podem exigir ampliar a descoberta. Fontes recompiladas,
receipts e saves são próprios de cada jogo. `verify` confere integridade e
arquitetura; gameplay e campanha têm validação própria.
[Contrato e pré-requisitos](docs/development.md#identificação-e-build-genéricos).

```sh
# Atualiza o runtime; refaz EE somente se a revisão do gerador mudou.
target/release/ps2-reloaded refresh-runtime gow2
# Escala interna experimental (1..8); padrão permanece 1×.
target/release/ps2-reloaded run gow2 --scale 2
# Acrescenta cobertura VU a partir de capturas privadas existentes.
target/release/ps2-reloaded compile-vu gow2 /private/vu-recordings
# Execução limitada para diagnóstico.
target/release/ps2-reloaded run gow2 --headless --frames 600 --timeout 120
```

Builds AOT ficam em `.work/ps2recomp/builds/`; saves persistentes ficam em
`.work/ps2recomp/saves/`, fora do staging. Atualizações podem recompilar
objetos invalidados; um início normal usa o executável existente.
[Persistência](docs/memory-cards.md) · [Controles](docs/input.md).

## Como o projeto funciona

Rust coordena identificação, manifests, ferramentas, integridade, processos
e saves. O pipeline PS2 Web traduz EE/VU para C++; Clang compila para a CPU
alvo. O runtime fornece serviços/dispositivos PS2; no fluxo GS nativo, Rust
seleciona Metal, Vulkan ou D3D12 conforme o host.
As adaptações gerais ficam em `patches/`, com preimages exatos, aplicadas a
uma área privada. Inputs comerciais e lógica/assets dos jogos são preservados.

- [Arquitetura e AOT](docs/architecture.md)
- [Desempenho, cache e perfil de execução](docs/performance.md)
- [Renderização: AA1, PCRTC, sampler e VSync](docs/rendering.md)
- [Áudio, filas e cadência](docs/audio-timing.md)
- [Decisões técnicas](docs/research.md)
- [Desenvolvimento e validação](docs/development.md)
- [Próximos marcos](docs/master-plan.md)

ISO, BIOS, ELF/IRX, código gerado de jogos, snapshots, saves e assets
comerciais ficam fora do Git. [Documentação](docs/README.md).
