# GS sobre wgpu — experimental

**Português (Brasil)** · [English](README.en.md)

Backend de `GSDevice` para o GS do PCSX2 fixado em
[`third_party/pins.toml`](../../third_party/pins.toml). `GSState`,
`GSRendererHW`, cache, seletores e shaders continuam pertencendo ao GS.
Este componente traduz recursos e comandos para wgpu; os runners normais
dos jogos ainda usam o renderer do PS2 Web Recomp.

| Arquivo | Responsabilidade |
|---|---|
| `GSDeviceWGPU.h/.cpp` | Texturas, uploads, cópias, downloads, pipelines e submissão dos desenhos GS |
| `GSDeviceWGPUDisplay.cpp` | Composição PCRTC e entrelaçamento com shaders do GS |
| `Context.h` | Retém os handles de instance/device fornecidos pelo host; não cria adapter, janela, superfície ou áudio |
| `selector_macros.inc` | Mapeamento dos seletores GS para as variantes do shader Vulkan reutilizado |
| `tests/` | Entradas sintéticas, comparação com Metal original e caracterização SW |
| `provenance.json` | Revisão, hashes e transformações de interface dos recursos |

O host define os targets CMake `ps2_reloaded_gs_core` e
`ps2_reloaded_wgpu_native`, com includes, definições e dependências já
preparados. `PS2_RELOADED_PCSX2_SOURCE` aponta para a árvore fixada.
`add_subdirectory` cria a biblioteca estática `ps2_reloaded_gs_wgpu`.
O device do host precisa habilitar `Depth32FloatStencil8` e
`DualSourceBlending`. O host mantém `gswgpu::Context` vivo até destruir o device e fornece os
shaders adaptados. A preparação automática do GS/recursos ainda está pendente.

`PS2_RELOADED_GS_WGPU_TESTS=ON` acrescenta a fixture macOS
`ps2_reloaded_gs_wgpu_checks`; requer o target de serviços de teste
`ps2_reloaded_gs_test_host`. Ela recebe, nessa ordem, os caminhos do TFX
adaptado, `convert-wgpu.glsl` e os recursos Metal da versão fixada.
`merge-wgpu.glsl` e `interlace-wgpu.glsl` ficam ao lado do conversor.
A execução deve ser supervisionada com prazo finito; os callbacks têm
prazo interno de dez segundos. `--strict-sw-points` acrescenta o diferencial
HW/SW que continua reprovado em 18 pixels; seu exit code é não zero.

Implementação parcial: operações ausentes são recusadas explicitamente.
EXTBUF/YUV e vários conversores têm código, mas não receberam aceite.
As comparações cobrem um conjunto finito em Metal/M4, sem jogo ou FPS;
bootstrap completo, apresentação, integração AOT e Windows/Linux permanecem
pendentes. [Cobertura e limites](../../docs/evidence/gs-wgpu-assessment.json).

Código derivado do PCSX2 e este backend: **GPL-3.0-or-later**;
[termos completos](COPYING.GPLv3). Essa licença é específica deste componente.
