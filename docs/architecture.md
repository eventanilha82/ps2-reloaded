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
rasterização, amostragem e apresentação. A escala interna `PS2_SCALE` 1–8 é
escolhida ao iniciar e não exige recompilar o jogo; a CLI padrão usa 1×.
Escala interna, tamanho da janela e HiDPI são configurações distintas.
4K requer ampliar/validar o backend e medir frame time, imagem e áudio;
configuração Rust mantém 1× como padrão e identifica a ampliação como experimental.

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

## Backend gráfico por hardware — em avaliação

AOT e arquitetura gráfica resolvem custos diferentes. Traduzir EE/VU para
ARM64 preserva o trabalho de CPU; o GS atual rasteriza primitivas em compute
shaders. Metal compila esses shaders para a GPU, mas isso não transforma o
algoritmo em rasterização pelas unidades dedicadas da GPU.

A prioridade é avaliar o reaproveitamento do GS por hardware do PCSX2 antes
de investir mais em otimizações pontuais do compute. A implementação vigente
continua PS2 Web Recomp → wgpu → Metal; a alternativa ainda não está integrada.

| Alternativa | Benefício | Trabalho e limite |
|---|---|---|
| Compute GS existente | Preserva a integração, estados e backend wgpu atuais | C34 apresentou 47,9/47,8 FPS em um trecho de GoW II em 2×; não há evidência de paridade em 4× |
| Reutilizar GS por hardware do PCSX2 | Aproveita rasterização gráfica, cache de targets e pipelines especializados existentes | Exige isolar o componente, adaptar a interface e validar estados, sincronização e apresentação; FPS ainda não medido nesta integração |

O ponto de integração candidato é o consumidor da fila GS, após a ordenação
dos pacotes GIF. EE/VU AOT, DMA/VIF, IOP, áudio, input e cards continuam no
runtime atual. A ponte precisa cobrir:

- Pacotes GIF com estado separado por path e os sinais observáveis pela CPU.
- Registradores privilegiados, campos entrelaçados e apresentação no VBlank original.
- Transferências/readback com fence somente quando o consumidor exige os dados.
- Reset e snapshots identificados por backend, com migração ou recusa explícita
  de estados incompatíveis; memory cards permanecem independentes.
- Janela SDL/AppKit e ciclo de vida do device Metal sob um único proprietário.

O fonte oferece essas operações em `GS.h`/`GSState`, mas o alvo
`pcsx2-gsrunner` liga ao núcleo `PCSX2` completo. Configuração, Host, ImGui e
recursos também participam do componente: não há uma biblioteca GS pronta
para substituir `wgpu-native` no pacote instalado. O código GS usa
`GPL-3.0+`; adotá-lo exige pin, fontes/notices e revisão do pacote resultante.
PCSX2 continua sendo somente referência na implementação vigente.

A receita original do GSRunner exige SDL3 ≥ 3.2.6. Sua configuração ARM64,
com Qt/OpenGL/Vulkan desligados, parou pela ausência desse pacote de
desenvolvimento; nenhum GS foi compilado. Esse resultado limita a receita
upstream, sem provar que o componente GS isolado precisa substituir SDL2.

O primeiro critério da prova é construir um componente GS isolado sem
inicializar a CPU emulada do PCSX2. Depois vêm fixtures de transferências,
feedback/alpha/PCRTC, gameplay com AOT próprio e medições comparáveis em
1×/2×/4× com áudio. Uma execução gráfica de teste não fecha fidelidade ou
desempenho sustentado. Adoção troca o backend gráfico vigente; requer decisão
explícita antes da integração de produto.

[Medições e limites](performance.md) · Fontes PCSX2:
[interface GS](https://github.com/PCSX2/pcsx2/blob/1ccd6a8dc3574771c138849039d71951a3a1c175/pcsx2/GS/GS.h),
[build do GSRunner](https://github.com/PCSX2/pcsx2/blob/1ccd6a8dc3574771c138849039d71951a3a1c175/pcsx2-gsrunner/CMakeLists.txt).
