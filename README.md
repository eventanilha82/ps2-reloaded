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

**Use a sua própria ISO.** Você precisa possuir o jogo e fornecer a sua cópia
em ISO. O PS2 Reloaded distribui o framework e as ferramentas de build.
Jogos, BIOS e cartões de memória ficam fora dos pacotes.

## Prévia técnica

[Baixar a prévia v0.1.0-preview.1](https://github.com/eventanilha82/ps2-reloaded/releases/tag/v0.1.0-preview.1) · [Instalação e requisitos](docs/distribution.md#instalar-a-prévia-técnica)

| Plataforma | Backend | Escopo |
|---|---|---|
| macOS ARM64 (Apple Silicon) | Metal | Plataforma de referência para os dois jogos. ZIP de teste com assinatura local ad hoc e sem notarização. |
| Linux x86_64 | Vulkan | TAR.GZ experimental. Validação em VM com Vulkan/Lavapipe. |
| Windows x86_64 | Direct3D 12 | ZIP experimental. Extração, abertura da CLI e reparo em VM. |

### Capturas em 4K no Mac com chip M4

| *God of War* — SCUS_973.99 | *God of War II* — SCUS_974.81 |
|---|---|
| ![Kratos no ponto de save do balcão de Atenas](docs/screenshots/god-of-war-athens-4k.png) | ![Kratos ao lado do ponto de save no banho de Rhodes](docs/screenshots/god-of-war-ii-rhodes-4k.png) |
| **59,72 FPS** · Balcão de Atenas | **59,69 FPS** · Banho de Rhodes |

Capturas diretas da saída Metal em **3840 × 2160**, com escala interna **2×**.
A fluidez é a taxa de quadros apresentados em 29 segundos de cada cena,
com intervalo p99 de 16,67 ms, medida antes da leitura da imagem.
[Método e resultados](docs/evidence/macos-metal-uhd-preview-c1276.json).

Todos os direitos sobre *God of War* e *God of War II*, incluindo o conteúdo
mostrado nas capturas, pertencem à Sony Interactive Entertainment e aos
respectivos titulares. PS2 Reloaded é um projeto independente.
[PlayStation — avisos de direitos e marcas](https://www.playstation.com/en-us/legal/copyright-and-trademark-notice/).

[Controles](docs/input.md) · [Plano de evolução](docs/master-plan.md).

## Da ISO ao executável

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
contribuidores**. SDL2 fornece janela, input e áudio. O GS reutilizado do
**PCSX2 Dev Team** entrega Metal, Vulkan e Direct3D 12 na prévia.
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

No Mac, os dois jogos têm gameplay validado, saves carregados em processos
novos e reabertura pelo cache em 1× e 2×. O DualShock 4 foi validado em GoW II. No Mac com chip M4,
o candidato Metal mediu cerca de 60 apresentações/s em duas cenas a 2×,
com zero faltas registradas pelo runtime nos testes de transição. A escuta
da versão final tem aceite próprio. [Medição](docs/evidence/macos-metal-package-pacing-c1270.json) ·
[Compatibilidade](docs/compatibility.md).

O plano da prévia concentra M5–M7 nesse fluxo jogável e na entrega dos três
pacotes. A M8 amplia campanhas, fidelidade, escalas, hardware x86_64 e inclui
uma terceira ISO. A M9 traz a interface com configuração automática de vídeo
e controles. [Checklist da prévia](docs/master-plan.md#recorte-aprovado-para-a-prévia-técnica).

## Preparação do checkout de desenvolvimento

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

## Compilar e executar no checkout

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

ISO, BIOS, ELF/IRX, código gerado de jogos, snapshots, saves e arquivos usados
pelos jogos ficam fora do Git. [Documentação](docs/README.md).
