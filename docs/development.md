# Desenvolvimento e organização

**Português (Brasil)** · [English](en/development.md)

O projeto mantém uma CLI Rust pequena sobre o SDK e o runtime PS2 Web
Recomp fixados. GoW I e II compartilham a integração; código recompilado,
receipts e saves permanecem separados por jogo. Consulte o
[plano mestre](master-plan.md) e a [matriz de compatibilidade](compatibility.md)
antes de ampliar uma alegação de suporte.

## Mapa do código

| Caminho | Responsabilidade |
|---|---|
| `crates/launcher/` | Comandos, apresentação de resultados e contratos da CLI |
| `crates/game-manifest/` | Manifests e validação da configuração de cada jogo |
| `crates/runtime-bridge/` | Staging, patches auditados, build, execução supervisionada e integridade |
| `crates/runtime-bridge/src/ee_fpu.rs`, `native/ee_fpu/` | Preparo offline do PS2Float fixado, aritmética escalar EE/ACC e DIV/SQRT/RSQRT; matemática original GPL reutilizada |
| `crates/runtime-bridge/src/native_inputs.rs` | Inventário de headers e vínculo entre AOT e runtime após build bem-sucedido |
| `crates/runtime-bridge/src/native_tools.rs` | Cache dos recompiladores e regeneração por revisão EE/VU |
| `crates/runtime-bridge/src/native_tools_status.rs` | Inspeção sem preparo dos mesmos caches; distingue bootstrap, ausência, recibo atual e revisão anterior |
| `crates/runtime-bridge/src/native_tools_windows.rs` | Build nativo dos mesmos geradores EE/VU no Windows, cache próprio e verificação PE/SDK |
| `crates/runtime-bridge/src/gs_windows.rs` | Perfil das ferramentas instaladas, CMake supervisionado, opções CRT e dependências originais do GS no Windows |
| `crates/runtime-bridge/src/sdl_windows.rs`, `native/sdl/windows/` | SDL2 original estática no Windows, prefixo privado e contratos de eventos/joystick virtual/áudio dummy |
| `crates/runtime-bridge/src/windows_host.rs` | Liga o pipeline original ao toolchain/GS/SDL Windows; Git Bash instalado, caminhos e dependências verificados |
| `crates/runtime-bridge/src/gs_wgpu.rs` | Preparação auditada dos quatro shaders GS e header C++ embutível; [uso](../native/gs_wgpu/README.md) |
| `crates/runtime-bridge/src/gs_source.rs`, `gs_component.rs` | Fonte GS original verificada, extração de auxiliares e build supervisionado do componente por alvo |
| `crates/runtime-bridge/src/macos_libraries.rs` | Fechamento transitivo, cópias e relocação de dylibs/avisos fixados no macOS |
| `crates/runtime-bridge/src/gs_runtime.rs` | Registro atômico do GS nativo e verificação de artefatos/recursos na execução |
| `crates/runtime-bridge/src/gs_runner.rs`, `native/gs_wgpu/runtime/` | Build experimental GS/AOT, bootstrap e propriedade do host; importa o AOT existente sem regenerar o jogo |
| `scripts/disc_bridge.py` | Ponte para inspeção/preparação do disco e ferramentas existentes |
| `games/` | Configurações experimentais dos títulos; reconhecimento não certifica compatibilidade |
| `patches/` | Adaptações gerais reproduzíveis do runtime, com preimages exatos |
| `native/` | Helpers C++ do runtime/host e ponte Objective-C++ AppKit; copiados pelo staging |
| `native/gs_wgpu/` | Componente GS experimental e fixtures sintéticas; biblioteca CMake opt-in, fora do bootstrap vigente |
| `tests/` | Fixtures próprias, regressões e verificações do comportamento real reutilizado |
| `third_party/pins.toml`, `Cargo.lock` | Revisões e artefatos de dependências fixados |
| `docs/`, `docs/en/`, `docs/evidence/` | Contratos PT/EN e evidência numérica compartilhada |

A tradução MIPS/VU e a renderização acontecem no runtime reutilizado,
preparado em `.work/`; Rust coordena esse pipeline. Não se cria outro
compilador ou renderer neste repositório. Uma correção geral pertence ao
runtime existente e deve ter regressão que reproduza a falha anterior.
O manifest `ps2-web-recomp-aa1.toml` agrega também sampler, recuperação de
superfície e VSync: suas edições de `gpu.cpp` têm uma única preimage auditada.


No GitHub, `third_party/` contém apenas `pins.toml`. O bootstrap obtém os
checkouts de PS2 Web Recomp, SDL2 e SDK; Cargo usa o SDK por revisão Git.
SDL2 e wgpu-native ficam disponíveis ao build em `.tools/`. Nossas
adaptações são versionadas em `patches/`, sem vendorizar checkouts.

## Verificações aplicáveis

`scripts/check.sh` executa formatação, testes Rust, Clippy, build e testes
Python da CLI. `scripts/repo_check.py` confere fontes publicáveis, links PT/EN,
fixtures e pins; mudanças nativas exigem também os gates do componente alterado.
A revisão independente, os resultados brutos e os motivos de parada fazem
parte da evidência. O scanner fixado continua no fluxo de publicação.

A suíte `runtime-bridge` roda em uma invocação Cargo própria, com um thread
de teste; os demais membros mantêm o paralelismo padrão. Isso isola criação
de processos das verificações de liberação de locks: descritores herdados
podem conservar o [lock até o fechamento](https://doc.rust-lang.org/std/fs/struct.File.html#method.try_lock).
Os cenários explícitos de concorrência e timeout continuam obrigatórios,
com os mesmos asserts e prazos, sem retries de aprovação.

O SDK fornece bibliotecas e ferramentas reutilizadas. Seu template de launcher
Win32/GUI não define políticas deste framework nem bloqueia commits por
heurísticas de nomes ou convenções de layout. A CLI usa terminal, documentação
PT/EN e revisão Git exata, mantendo mensagens, conteúdo e integridade verificáveis.
CI com builds/pacotes nativos e testes do efeito de cada opção continuam no
checklist M7. A [matriz da CLI](cli-validation.md) associa opções ao efeito
conferido e às lacunas, incluindo o ciclo incremental de origem direta.
Uma convenção alternativa não comprova esses resultados.
Exigências de terceiros sem utilidade técnica clara devem ser apresentadas
ao proprietário antes de serem incorporadas.

## Diagnóstico das ferramentas

`doctor` informa o alvo GS do host, a revisão do runtime e os geradores EE/VU.
A inspeção reutiliza os caminhos do builder. Código de saída 0 significa que o
diagnóstico terminou; os estados e dependências abaixo determinam o próximo passo.

| Estado | Interpretação |
|---|---|
| `pending` | Os geradores serão preparados no primeiro build nativo; esperado no bootstrap Linux |
| `bootstrap` | Geradores originais disponíveis no Mac, com arquitetura conferida |
| `unrecorded` | Há binários adaptados com arquitetura conferida, mas falta seu recibo |
| `adapted-verified` | Revisões atuais, hashes dos executáveis e arquitetura conferem com o recibo local |
| `adapted-outdated` | No Unix, os binários conferem com um recibo de revisão anterior; o próximo build precisa atualizá-los |

Recibo malformado, binário ausente/corrompido ou arquitetura errada resultam em
erro, inclusive em caches antigos. A inspeção lê os arquivos; preserva cache,
recibos e estado. No Windows, confere também o fingerprint gravado das fontes;
a chave do diretório inclui a revisão, e metadados divergentes nessa chave são erro.
O recibo Unix não registra a árvore de fontes inteira.

SDL é informado por alvo; os prefixes privados Windows são selecionados pelo
build. O ambiente MSVC inativo aparece como preparação necessária. A execução
de um jogo já compilado usa o recibo e os recursos de seu próprio artefato.
A presença de configurações SDL, bibliotecas wgpu ou ferramentas não homologa
prontidão global, GPU, desempenho ou compatibilidade de jogos. A inspeção pública
passou nos três alvos com controles de cache e estado. [Escopo](evidence/native-tool-diagnostics.json).

## Estado privado e cache

### Transferência do workspace

Copie a pasta completa, incluindo `.git`, `.work`, `.tools`, `.cache` e
`third_party`. Um clone do remoto não contém os saves, entradas comerciais
ou referências privadas. ISOs externas permanecem no local original. Pare
jogos e builds antes da cópia.

Com o código commitado, `python3 scripts/workspace_transfer.py snapshot`
grava `.work/workspace-transfer.json`: hashes do código e artefatos críticos,
mais metadados dos arquivos privados retidos e dependências. Não move
arquivos nem baixa placeholders. Saída 2 indica itens ainda no iCloud;
não comprova disponibilidade offline ou cópia completa.

No destino, antes de ajustar receipts ou reconstruir caches:

```sh
git status --short
git log -1 --oneline
git fsck --full
python3 scripts/workspace_transfer.py verify
```

Confira erros, hashes e itens em nuvem. Metadados não comprovam identidade
de conteúdo. Preserve a origem até validar os saves e o ambiente no destino.

| Caminho absoluto | Tratamento após a transferência |
|---|---|
| Receipts ativos normais/C47 `games/*/build.json` | Rebase explícito de `runner`, `elf`, `save_dir` e `build_log`; preservar hashes e ISO externa |
| Receitas privadas M5 e plano do oráculo | Atualizar paths da próxima execução; preservar os registros históricos |
| Bundles temporários do PCSX2 | Recriar por `stage_reference.py` |
| CMake/Ninja, exportações GS, Cargo e rpaths | Reconfigurar/reconstruir no novo caminho; não substituir texto globalmente |
| Cards, snapshots, AOT e código gerado | Preservar os bytes e respeitar ABI/versão de estado |

GO para iniciar a transferência não certifica migração concluída nem M6.
O próximo build GS deve importar o estado C47 coerente pelo argumento
`STATE_DIRECTORY` de `build_gs_runner`. O novo Metal ainda exige build
completo, execução e aceite próprios.

Bootstrap e `script/build_and_run.sh` usam release para o launcher; `--debug`
no script seleciona o perfil de desenvolvimento e LLDB. Checks locais mantêm
debug, e o CI também executa os testes CLI sintéticos contra release.
`PS2_RELOADED_TEST_CLI=target/release/ps2-reloaded python3 -m unittest discover -s tests -p test_cli.py -v`
repete esse teste com o binário release já compilado.
[Preparação e medição de desempenho](performance.md).

| Diretório ignorado | Uso e regra de manutenção |
|---|---|
| `third_party/*/` | Checkouts de dependências/referências; não editar para esconder adaptações |
| `.tools/`, `.cache/`, `target/` | Ferramentas locais e caches; preservar para execução aquecida |
| `.work/ps2recomp/builds/` | Builds privados, fontes EE/VU e objetos AOT reaproveitáveis |
| `.work/native-tools/adapted*` | Ferramentas/source staging auditados; bootstrap original preservado |
| `.work/gs-wgpu/resources/` | Shaders GS adaptados, header e receipt por hash do manifesto; fora do runner vigente |
| `.work/gs-wgpu/source/`, `component/` | Fonte verificada, objetos, bibliotecas e fixture do GS experimental; pré-requisitos de desenvolvimento fixados |
| `.work/gs/` | Objetos e bibliotecas do GS no Windows, com slots curtos vinculados ao SHA-256 completo |
| `.work/gs-tools/` | Perfis temporários do CMake, dos geradores e das sondas GS/SDL no Windows. Perfis antigos são movidos para `.previous`, fora das árvores de artefatos verificadas. |
| `.work/gs-wgpu/runners/` | Staging e executáveis GS/AOT experimentais por jogo/revisão; não substituem os receipts normais |
| `<state-dir>/native-gs/artifacts/` | Cópias verificadas do GS nativo por hash de origem; não dependem dos objetos AOT de build |
| `<state-dir>/metal-pipelines/` | Perfis descartáveis de seletores observados no GS/Metal, por jogo, escala e origem do runner |
| `.work/ps2recomp/games/` | Receipts ativos que identificam o build e seu hash |
| `.work/ps2recomp/saves/` | Saves persistentes; rebuild e limpeza não removem ou reescrevem cards |
| Demais áreas de `.work/` | Logs, comparações, snapshots e evidências privadas |

Sem `--native-gs`, `refresh-runtime` atualiza o runtime e regenera EE quando muda a revisão do
gerador, a partir do ELF e das entradas originais já descobertas. Fontes VU
são preservadas; o gerador só regrava conteúdo alterado. A preparação valida
o checkout antes de configurar ferramentas e recusa roots de cache que sejam
symlinks. O link é forçado com backup para impedir que um binário restaurado
com timestamp recente esconda objetos atuais após falha.
O build incremental pode recompilar objetos invalidados; registre o
que foi efetivamente reaproveitado. Não transforme tamanho/mtime em uma
afirmação de hash de conteúdo. Inputs comerciais continuam somente leitura.

## Cobertura VU incremental

O runtime existente grava programas VU1 ausentes no diretório indicado por
`PS2_VU_RECORD`. `compile-vu JOGO GRAVAÇÕES` acrescenta esses arquivos ao
conjunto do build normal e executa o `vurecomp` original. O conjunto acumulado
precisa acompanhar os fontes importados: o compilador regenera todas as
unidades `vu1_*` e a tabela a partir dele, incluindo destinos de salto.

Rust relinka e atualiza o vínculo entre archive e headers. Quando a revisão
do gerador EE continua válida, seus fontes são preservados. Execute
`build-gs` novamente para importar o novo AOT no GS nativo; o perfil anterior
permanece como controle até o aceite. Gravações e código derivado do jogo
ficam na área privada. O aceite compara estado inteiro, PCM, ciclos e imagens;
FPS, progressão e transições de janela têm medições próprias.
[Qualificação em GoW I](evidence/vu-aot-gow1.json).

### Continuação do perfil nativo direto

```sh
target/release/ps2-reloaded compile-vu JOGO GRAVACOES --native-gs --source-archive "$PCSX2_ARCHIVE"
target/release/ps2-reloaded refresh-runtime JOGO --native-gs --source-archive "$PCSX2_ARCHIVE"
```

Esses comandos usam o perfil criado por `build-gs --iso`; a importação legada
continua pelo build ordinário. No Windows, acrescente `--dependency-archives`
com as mesmas fontes GS/SDL fixadas usadas no build inicial.

`gs_incremental.rs` verifica archive/headers, fontes geradas, entradas,
módulos, overlays e VUs anteriores. Copia os inputs de descoberta para um
stage novo, incorpora gravações de 16 KiB e executa o `port.sh --no-explore`
original. Esse fluxo refaz EE/VU e o link, inclusive o tratamento original de
executáveis especiais; o refresh ordinário conserva sua regeneração por
revisão. A execução posterior pelo cache continua sem tradução.

A origem v3 conserva a descoberta inicial uma vez e registra separadamente o
AOT atual, operação, gravações e hash da origem anterior. Formatos v1/v2 seguem
legíveis. Conflitos de gravação, inputs alterados e cancelamento recusam a
publicação; runner, receipt e saves anteriores continuam selecionados até a
nova verificação. A descoberta inicial não é apresentada como uma nova execução.

A prova Mac ARM64 usa ambos os mixers: VU interpretada 1→0, dump completo de
36 MiB EE/IOP/SPU2 e ciclos iguais; recusa de corrupção, cancelamento real e
retry. Jogos, áudio/janela físicos, desempenho e repetição Linux/Windows têm
aceite próprio. [Contrato executável](../scripts/gs_incremental_smoke.py) ·
[Escopo](evidence/native-incremental.json).

Os dois GoWs percorrem ISO direto → VU incremental → refresh no Mac.
GoW II reduz chamadas VU interpretadas de 283 a zero no trecho qualificado;
GoW I confere duas sequências de input, amplia novamente a cobertura pelo
mesmo comando e chega a zero em ambas. Estado inteiro, PCM, ciclos e imagens
amostradas permanecem iguais aos controles; aberturas pela CLI conservam o
cache. São continuações finitas em 2×, com aceite AV/FPS e campanhas separado.
[GoW I](evidence/gow1-native-iso-lifecycle.json) ·
[GoW II](evidence/gow2-native-iso-lifecycle.json).

## Coerência numérica EE e AOT

O bootstrap prepara `PS2Float.cpp/.h` e `common/BitUtils.h` fixados em `.cache/ee-fpu/<revisão>`.
Build, refresh e execução não fazem download. Rust confere hashes completos
e os trechos matemáticos/auxiliares da receita; deriva uma única unidade C++ para `ps2runtime`,
com interface numérica e linkage interno. As flags EE e a VU mantêm seus
contratos próprios. [Fonte e licença](../native/ee_fpu/README.md).

Uma revisão de conteúdo passada pelo target CMake invalida os objetos
runtime/AOT juntos, inclusive com timestamps de cache restaurado. O receipt
bem-sucedido registra o hash do archive e de todos os headers efetivos.
A importação GS recusa vínculo ausente ou divergente antes de compilar.
Um runner antigo continua executável; use `refresh-runtime` explícito para
atualizar a aritmética ou preparar seu AOT para importação GS. Falhas mantêm
o runner anterior e exigem retry íntegro. [Gate C45](evidence/fpu-rsqrt-runtime.json).

EE e VU têm revisões próprias no cache. Ao atualizar o gerador VU,
`refresh-runtime` recompila as gravações de microprogramas e verifica
se o registro ainda contém todos os programas anteriores. Use
`scripts/ee_reference_smoke.py --suite vu-p-timing` após compilar a CLI
para conferir o despacho AOT e a visibilidade de P nos intérpretes.
[Teste C234](evidence/vu-p-timing.json).

## Cadência CRT

`ps2-web-recomp-video-timing.toml` deriva o período dos campos CRT já
serializados pelo runtime. A receita de `system.cpp` conserva o prazo do
vblank no callback e o reconstrói pelo timestamp existente ao carregar um
snapshot. A conversão de frequência mantém a precisão observada na referência;
clocks EE/IOP e headers públicos não mudam. `refresh-runtime` atualiza os
objetos de runtime preservando o archive AOT coerente. O mesmo staging atende
ao runner normal e ao GS experimental, com hashes próprios do seam GS.
[Gate reproduzível e escopo](differential-testing.md#cadência-de-vídeo-por-modo-crt).

## Transferências VIF

`ps2-web-recomp-vif.toml` adapta o decoder existente no staging privado.
Contagem WL=0, ROW em MODE3, formato V4_5 e registradores de espera possuem
oráculo publicado e controles de estado separados. O gate nativo confere
164.224 bytes e recusa alteração da fonte upstream ou staging por link.
O gate de interrupções compara seis leituras completas MASK/STAT de console;
360 controles separam estado, MRK/MII/STC/INTC e papéis EE/VU. Preenchimento
sem máscara, execução parcial ampliada, DMA chain e timing continuam abertos.
[Método](differential-testing.md#transferências-dmavif) ·
[Interrupções](differential-testing.md#interrupções-vif-e-mark).

## Build experimental do runner GS

A CLI oferece dois modos: importar AOT normal no macOS ARM64 ou descobrir e
recompilar uma ISO diretamente no macOS/Metal e Linux/Vulkan. Ambos exigem
os pré-requisitos GS fixados. O archive é local; este comando não baixa fontes:

```sh
target/debug/ps2-reloaded build-gs gow2 "$PCSX2_ARCHIVE"
target/debug/ps2-reloaded verify gow2 --native-gs
target/debug/ps2-reloaded run gow2 --native-gs --scale 2
```

`PCSX2_ARCHIVE` identifica o arquivo de fontes fixado em `pins.toml`.
Use `gow1` para o outro título e o mesmo `--state-dir` em todos os comandos.
Sem `--iso`, `build-gs` devolve o recibo JSON e compila sem executar o jogo. `run` reutiliza
a supervisão, cancelamento, limites, assinatura local e host SDL/áudio existentes.
Para execução sem janela, `--headless --frames N --timeout S` limita a prova.
O backend continua opt-in; foco, áudio e transições precisam de aceite próprio.

### Staging de execução no macOS

Cada jogo usa `<state-dir>/runs/<jogo>/current/` para uma cópia de execução.
Toda abertura cria outro arquivo temporário, assina e verifica com codesign,
confere a arquitetura e publica pelo `put_in_place` do SDK. O caminho é
reutilizado; o vnode é renovado. O artefato do build permanece intacto.
A troca usa rename no caminho normal; não promete recuperação transacional
contra toda interrupção do fallback do sistema de arquivos.

O lock por jogo cobre preparação e espera pelo processo. As bibliotecas
relativas ficam por identidade: um bundle válido é verificado e reutilizado,
sem multiplicá-lo a cada sessão. Bundles anteriores permanecem disponíveis;
a morte abrupta da CLI e seus efeitos sobre processos/cards mantêm aceite
próprio. Diretórios históricos por timestamp não são varridos automaticamente.

Cada log tem um arquivo `.origin.json` com estado `prepared`, caminho/SHA
do artefato e da cópia assinada, device/inode e identidade das bibliotecas.
Ele registra preparação; o log e o término do processo comprovam execução.
A fixture de processo não emula PS2. Regressões: `tests/test_launch_staging.py`;
[escopo nativo e limites](evidence/launch-staging.json).

Para experimentar o DSP SPU2 original, acrescente --spu2 pcsx2 ao build-gs.
O padrão --spu2 web-recomp conserva o mixer vigente. A seleção entra no cache,
na origem e no receipt, sem recompilar o AOT EE/VU já coerente. Run verifica
uma confirmação do mixer no log dos novos artefatos.

O formato da máquina identifica renderer/mixer e conserva os leitores
legados descritos no [contrato de snapshots](architecture.md#snapshots-e-threads-ee).
Trocar de mixer exige carregar pelo memory card; outra família é recusada
no cabeçalho. Leitura legada não homologa fidelidade de todo estado privado
anterior. O formato do memory card permanece intacto.

`build-gs.json` registra cópias independentes de runner, ELF, origem, recursos
e bibliotecas próprias em `<state-dir>/native-gs/artifacts/<hash-da-origem>/`.
Metal usa as três bibliotecas GPU originais; Vulkan conserva o inventário GLSL.
A publicação do recibo é atômica, sob o mesmo lock do build: uma falha deixa
o artefato selecionado anterior disponível. Um refresh AOT posterior não
altera código já vinculado. Refaça `build-gs` para incorporar suas mudanças.

O ELF conserva o nome original em `disc/<nome>` dentro do artefato. O campo
`boot_elf_name` entra na origem verificada por hash: o runtime monta `argv[0]`
a partir desse nome, como no boot normal. Origens anteriores sem o campo
mantêm o layout `boot.elf`; refaça `build-gs` com a CLI nova para corrigir a
identidade de boot. Nome, diretório e arquivo são conferidos antes do acesso.
[Contrato e regressão C55](evidence/native-gs-boot-identity.json).

Antes de executar, Rust confere ISO/ELF/runner, origem, inventário fixado dos
shaders e o conjunto de bibliotecas dinâmicas do GS. O host recebe o diretório de
recursos verificado; a execução não depende do cache de shaders do compilador.
Links em artefatos privados, hashes divergentes e backend incompatível causam
recusa. O log deve confirmar escala efetiva, parada normal e destruição do GS
na thread proprietária. Falta de amostras de áudio e FPS têm gates separados.
Novos builds guardam oito dylibs e seus avisos em `libraries/<hash>/`,
com fontes e bytes fixados em `pins.toml`. O fechamento inclui Brotli e
SharpYUV. Caminhos de carregamento são relativos; as cópias recebem assinatura
ad hoc e viajam com cada launch copy. Receipts antigos conservam seu contrato
de bibliotecas externas; `build-gs` gera a versão independente.
O pacote GS/Metal pode fornecer headers e bibliotecas fixados em
`share/gs-macos`; Rust verifica seu inventário antes/depois do build e CMake
importa esse prefixo sem `pkg-config`. Sem prefixo, o checkout usa os pacotes
de desenvolvimento instalados. O comando não instala ferramentas. [Distribuição e escopo](distribution.md#bibliotecas-do-gsmetal).

`python3 scripts/gs_native_smoke.py --source-archive "$PCSX2_ARCHIVE"` verifica
o fluxo real em projeto isolado com ELF/ISO próprios, escalas 1×/2×/4×,
recursos fora do cache original e controles negativos. Uma política de teste
nega Homebrew/cache GS; um probe confirma a negação. Usa áudio dummy e não
abre janela; seu resultado não qualifica a experiência dos jogos.

No modo de importação, Rust verifica o build normal, confere os headers usados pelo AOT e prepara
o runtime/host original com adaptações exatas no consumidor GS. CMake importa
o AOT e os targets exportados do componente, compilando o runtime e a ponte
de host. Não regenera EE/VU nem usa os serviços de teste do componente.

O teste de propriedade atende a [fila principal do macOS](https://developer.apple.com/documentation/dispatch/dispatch_get_main_queue)
enquanto as threads criam e fecham o device Metal original. Essas operações
usam despacho síncrono para o AppKit mesmo sem janela; bloquear a thread
principal no `join` impediria o teste de terminar. O contrato é do host,
com o renderer original preservado. [Validação](evidence/gs-metal-build.json).

A identidade inclui fontes, adaptações, SDL, AOT e receipt do componente.
Fontes/headers GS, bibliotecas e inputs são conferidos antes/depois do build;
alterações durante a compilação impedem instalar o resultado. Locks separam
jogo, componente e runner. Staging incompleto não se torna cache válido;
o executável experimental anterior é preservado durante compilação e assinatura.
Builds aquecidos reaproveitam os objetos compatíveis. Receipts, runner normal,
AOT e cards não são reescritos por essa entrada.

O envelope interno GS/Metal formato 5 conserva targets físicos, épocas,
transferências, cursores GIF, primitivas pendentes e os dois contadores do
VSync anterior. Lê 1/2/3/4 com suas limitações anteriores.
[Histórico ocioso](rendering.md#histórico-de-frames-ociosos-nos-snapshots).
GS/wgpu mantém formato 2. O Rust vincula a versão do envelope à origem do
artefato. Paridade visual completa, desempenho/áudio com foco e outras
plataformas mantêm aceite separado.
[Estado e limites](rendering.md#estado-físico-dos-targets-gsmetal).

O componente prepara uma árvore ativa completa, identificada pelas receitas,
com oito arquivos adaptados: cobertura/crescimento e clear RTA no renderer,
histórico e proteção de campos no cache, vértices/cursores em `GSState.h`,
histórico de uploads em `GSState.cpp`, inicialização/clear no device Metal
acesso aos contadores do VSync anterior em `GSRenderer.h` e configuração de
feedback no seletor Vulkan. Os demais arquivos conservam
seus hashes.
Fontes, includes relativos, PCH e consumidores usam a mesma árvore; isso evita
compilar declarações diferentes da mesma classe. O inventário completo é
conferido antes/depois do build. Header alterado, arquivo extra ou link causam
recusa; o cache inconsistente não é reparado silenciosamente. O receipt
registra as oito adaptações e preserva os 2.934 arquivos da árvore original.
O argumento interno `--upload-spans-only` verifica a entrega parcial de
pixels: ledger lógico de 13 formatos e imagem RGBA física CT32 em 1×–4×.
O argumento interno `--dirty-union-only` verifica a coalescência exata
de registros sujos contra um oracle escalar, sem CPU guest ou janela.
O argumento `--partial-growth-only` verifica 96 cenários de crescimento
em 1×–4×. Há 80 uploads CT32/CT24/H8/H4 sobre CT32 e 16 uploads CT16/CT16S
sobre targets do próprio formato. O teste confere a VRAM da CPU, as
amostras físicas, o sprite consumidor e o FIFO. Em CT16/CT16S, também
confere o retorno do consumidor CT32 e a conversão de alfa pela GPU.
[Cobertura CT32](evidence/gs-layout-fields.json) · [Cobertura CT16/CT16S](evidence/gs-ct16-growth.json).
A suíte nativa acrescenta 768 recortes de readback direto em oito layouts
CT/Z em 1×–4×: entrada GPU conferida, conversão literal e VRAM inteira.
Não grava capturas no uso normal. [Escopo](evidence/gs-native-readback.json).
Na fixture Metal, `--strict-flush-invariance` compara salvar com executar
sem salvar; C66 passa no conjunto qualificado. O transporte GS4 e a
coerência do cache são verificados separadamente. O diagnóstico
`--strict-upscaled-rta-history` continua reprovado, com 95.876 diferenças
no histórico RTA ampliado da referência Metal bruta. [Mecanismo e limites](rendering.md#alfa-dos-clears-rta-no-gs-experimental).

## Pacote e bootstrap

[Distribuição](distribution.md) descreve o ZIP candidato e a instalação sem
Rust/Cargo. `bootstrap.sh --dependencies-only` exige e conserva `bin/ps2-reloaded`;
a CLI pronta prepara as duas fontes EE por um comando interno, sem chamar Cargo.
O bootstrap completo compila a CLI antes desse preparo. A receita
`SDL2-native.toml` confere os preimages e aplica `VERBATIM` à cópia de headers
e às duas gerações Wayland em `.work/sdl2-source`. Isso conserva espaços,
Unicode e apóstrofos nos argumentos. Somente os dois arquivos CMake adaptados
são copiados; o checkout fica intacto. `.work/sdl2-native` é um cache
separado, preservando o antigo `.work/sdl2`. O preflight recusa links nos
principais destinos graváveis; a auditoria de fontes tem limite de 120 s.

## Ciclo de alteração

1. Leia `AGENTS.md`, pesquisa, progresso e compatibilidade; consulte as APIs
   de dependências relevantes ao código alterado.
2. Trabalhe na `main` atual. Faça a menor correção geral que resolva o
   comportamento medido, com teste sintético relevante.
3. Mantenha preimages, pins, documentação PT/EN e evidência sanitizada juntos.
   Preserve falhas e motivos de parada; exit 0 sozinho não prova sucesso.
4. Execute `scripts/check.sh` e `python3 scripts/repo_check.py`. Para código
   nativo, acrescente `scripts/check.sh --native`; para gráficos, execute
   `PS2_GS=off python3 scripts/native_smoke.py --gpu` em Metal real.
   O smoke informa o caminho do relatório da execução em `.work/`.
5. Faça revisão independente, corrija os apontamentos e execute o scanner
   fixado descrito em [CONTRIBUTING](../CONTRIBUTING.md). Crie commits focados
   Conventional Commits na `main` e confira a CI após o envio autorizado.
6. Preserve o histórico publicado, os saves e as evidências; mantenha somente
   `main`. Não publique código derivado dos jogos.

O check nativo inclui o [oráculo EE congelado](differential-testing.md).
Para localizar um fix, comece pelo [registro de adaptações](CONTRIBUTIONS.md).
CI Linux confere a CLI e fontes publicáveis; execução Metal e homologação
de cada jogo têm evidências próprias. Nenhum desses checks certifica campanha.

## Limpeza recuperável

Use o build verificado nas repetições e limite capturas e estados ao trecho
em análise. Encerre o teste com os comandos, hashes, resultados e pontos de
retomada necessários. Faça a triagem de `.work` e do TMPDIR antes do próximo
lote. A meta local de 13 GB cobre o workspace inteiro.
Os testes sintéticos de staging GS removem seu diretório quando passam e
preservam os arquivos de diagnóstico em caso de falha.

Confira receipts ativos, processos, worktrees e alterações locais antes de
retirar algo. Preserve saves, ferramentas instaladas, builds aquecidos e
originais de evidências. Builds sintéticos antigos e cópias descartadas só
saem após inventário; use a Lixeira com origem e destino de restauração.
Mover à Lixeira não libera espaço até ela ser esvaziada pelo usuário.

Antes de retirar branches, preserve suas refs em um bundle privado e
verifique-o. Guarde os SHAs e o inventário de restauração fora da árvore
publicável. Exemplo de recuperação:

```sh
git bundle verify .work/maintenance/retired-branches.bundle
git fetch .work/maintenance/retired-branches.bundle \
  refs/heads/codex/tema
git show --stat FETCH_HEAD
```

Reconfira os SHAs remotos antes de excluir uma branch; squash não preserva
a ancestralidade da branch original. Feche PRs substituídos após conferir
que a funcionalidade foi incorporada ou retirada explicitamente.

## Componente GS/Vulkan em Linux

O builder isolado reutiliza `GSDeviceVK`, frontend, cache e GLSL originais do
PCSX2. CMake seleciona fontes Linux e emissores ARM64/x86_64; Rust verifica
árvores, dependências, arquivos ligados e recursos antes/depois do build.
O perfil de desenvolvimento é Debian 12, com versões em `pins.toml`.
Não incorpora execução EE/VU/IOP do PCSX2.

```sh
python3 scripts/prepare_gs_vulkan.py --archive "$SHADERC_ARCHIVE"
python3 scripts/gs_vulkan_smoke.py --source-archive "$PCSX2_ARCHIVE"
```

O primeiro comando também aceita `--download` para obter somente a fonte
Shaderc fixada. Não instala compilador ou pacote. A CAPI original é compilada
como biblioteca compartilhada com os arquivos estáticos compatíveis instalados;
não usa a biblioteca compartilhada incompleta da distribuição. Uma compilação
GLSL→SPIR-V completa verifica essa fronteira antes de iniciar o GS.

O smoke escolhe explicitamente Lavapipe; `--icd` permite informar outro ICD.
Registra dispositivo, driver, API, capacidades, hashes e encerramento dos
processos em `.work/gs-vulkan-smoke/`. Exerce desenho/FIFO, planos físicos,
continuação de targets e rejeição de estados incompatíveis em 1×/2×.
O builder Rust e 64 checks passaram no job próprio x86_64/Lavapipe,
separado dos checks da CLI. [Evidência](evidence/gs-vulkan-component.json).
Esse teste do componente não valida apresentação, áudio, EE/VU AOT ou jogos Linux.
O fluxo completo experimental usa `build-gs --iso`, descrito abaixo; importar
um archive normal pelo modo sem `--iso` continua restrito ao macOS.

## Host AOT nativo compartilhado

`native/gs_wgpu/runtime/CMakeLists.txt` liga o runtime EE/VU PS2 Web, o GS
original e o mesmo host SDL/áudio. O driver aceita exatamente uma entrada:

| Entrada CMake | Artefatos |
|---|---|
| `PS2_RELOADED_GAME_AOT` | Archive já verificado; preserva `ps2run_gs` |
| `PS2_RELOADED_GAME_GENERATED` | Fontes EE/VU do recompilador existente; produz `libps2game.a` e `ps2run` |

O modo gerado acompanha novos `.cpp` entre builds por `CONFIGURE_DEPENDS`.
A revisão de conteúdo invalida os objetos AOT/runtime/host; o modo importado
mantém o archive imutável. `build-gs --iso` usa o modo gerado; a importação
legada permanece separada, sem transformar um receipt normal em outra origem.

No Vulkan, o host entrega o descritor SDL antes da primeira criação do GS.
O device original seleciona extensões WSI, swapchain e fila de apresentação
com essa `WindowInfo`; o aquecimento segue a mesma ordem. Um device já criado
headless recusa attachment posterior antes de alterar seu estado.

O encerramento publica o mesmo resultado e contador VU reais depois de
fechar o GS na thread proprietária. O caminho headless retorna ao wrapper;
o host de janela publica antes do `std::_Exit` já existente, após aguardar
suas threads de emulação/render e fechar o SDL. O verifier exige o marcador
canônico de encerramento; o contador VU é um diagnóstico separado.

A ponte transporta `WindowTarget` inteiro: NSView no Metal, display/XID no
X11 e display/surface no Wayland. Mantém os eventos, filas, clocks e política
de superfície existentes. Não corrige por si só o áudio após minimizar.
Objective-C e flags Apple ficam restritos ao macOS; Linux usa o Vulkan original.
O digest de comandos reaproveita SHA-256 do LZMA já ligado ao GS, preservando
o domínio e a ordem dos bytes sem outra dependência.

O Vulkan usa famílias de snapshot próprias: 18/19 em x86_64 e 20/21 em
ARM64, respectivamente mixer PS2 Web/original. Não aceita estados de outro
ISA/mixer; a política Metal e seus leitores legados permanecem iguais.
O envelope GS5 interno e o formato externo de máquina têm versões distintas.

No Linux, o driver copia o Shaderc fixado para `libraries/` ao lado do
executável e usa somente `$ORIGIN/libraries` como RUNPATH próprio. Bibliotecas
do sistema, loader e ICD continuam pré-requisitos declarados do ambiente.
Isso não qualifica instalação limpa ou empacotamento completo.
[Evidência e limites](evidence/native-aot-host.json).

O target macOS `ps2_reloaded_gs_surface_checks`, excluído do build normal,
testa o ciclo de superfície com o GS real e uma `NSView` sem janela. Use o
diretório de um build GS/Metal recente e um caminho novo para o estado próprio:

```sh
cmake --build "$BUILD_DIR" --target ps2_reloaded_gs_surface_checks
"$BUILD_DIR/ps2_reloaded_gs_surface_checks" "$METAL_RESOURCES" "$OWN_STATE"
```

`BUILD_DIR` é a pasta que contém o `build.ninja` do runner; `METAL_RESOURCES`
é o `resource_directory` verificado na origem do artefato. O teste não cria
janela nem abre dispositivo de áudio. Não homologa a transição interativa
ou FPS do jogo. [Contrato](audio-timing.md#suspensão-da-superfície-metal).

## Build nativo direto da ISO

```sh
./scripts/bootstrap.sh
target/release/ps2-reloaded build-gs gow2 "$PCSX2_ARCHIVE" --iso "$GAME_ISO" --frames 3000 --rounds 8
target/release/ps2-reloaded verify gow2 --native-gs
target/release/ps2-reloaded run gow2 --native-gs --scale 2
```

`--iso` dispensa o build normal e reutiliza o `port.sh` preparado do PS2 Web:
extrai o ELF original, descobre entradas/overlays, grava microprogramas VU e
usa os recompiladores EE/VU existentes. CMake liga as fontes geradas ao GS
nativo e ao host SDL/áudio compartilhado. A descoberta executa trechos do jogo;
`--frames` limita cada rodada e `--rounds` limita as iterações (1–32). A ausência
de miss nas rodadas observadas não demonstra cobertura completa do jogo.

A origem v2 registra `direct-iso`, limites, paradas, ferramentas, fontes
geradas e o vínculo AOT/headers. Não cria nem exige um `build.json` normal.
A origem v1 conserva a importação pelo SHA do receipt normal; a v3 registra
a [continuação incremental](#continuação-do-perfil-nativo-direto). Misturar
os contratos de origem é recusado. O novo perfil só é selecionado após verificar todos
os artefatos, sob lock por jogo. Falha preserva o perfil anterior e os cards.

No Linux, `bootstrap.sh` exige ferramentas já instaladas e prepara as fontes,
SDL2 estático e Shaderc fixados dentro do workspace. O perfil Debian 12 usa
Clang 19/libc++ somente nos tradutores por causa de `std::format`; runtime,
AOT e GS usam Clang/libstdc++ do perfil GS. Não exporta flags entre toolchains.
SDL mantém X11/Wayland/Vulkan e áudio ALSA/Pulse. Os pré-requisitos estão no
job Linux da CI; o bootstrap não instala compiladores ou pacotes do sistema.

A biblioteca Shaderc própria viaja por hash no artefato. `verify/run` confere
a resolução das SONAMEs declaradas do sistema, sem fixar os bytes de libc do
host. Loader e ICD Vulkan permanecem pré-requisitos do sistema; `LD_LIBRARY_PATH`,
`LD_PRELOAD` e `LD_AUDIT` não mudam o diagnóstico ou o lançamento. Os recursos GLSL preservam
caminhos confinados e hashes. Isso ainda não é um pacote de instalação limpa.

`python3 scripts/gs_iso_smoke.py --source-archive "$PCSX2_ARCHIVE"` percorre o
fluxo real com ISO MIPS própria: entrada indireta, efeito VU literal com
controle sem MSCAL, desenho/FIFO, registro, recusas e estado retomado inteiro.
No Linux, `--component-checks --virtual-window` inclui os checks GS e uma
janela SDL X11 virtual com áudio dummy. O servidor é um filho direto do
supervisor, com `-displayfd`, prontidão limitada, `wait` e ausência do grupo
conferidos; o processo da CLI é supervisionado separadamente. Falhas exibem
caudas limitadas dos logs, sem dispensar o teste gráfico ou a limpeza.
O fluxo com ISO própria passou no Mac e na CI Linux x86_64/Lavapipe, com
172 checks GS e janelas X11 normal/com aquecimento. Jogos Linux, GPU física,
áudio real, FPS, Wayland e campanhas continuam com aceite próprio. [Evidência e limites](evidence/native-iso-build.json).

## Identificação e build genéricos

`inspect` resolve metadados conhecidos pelo boot ELF ou cria um perfil
experimental: identidade saneada com prefixo do hash ELF, escala 1× e timing
original. O hash ELF completo continua separando os saves. IDs e configurações
conhecidos são preservados; perfis automáticos não gravam novos manifests no Git.
O ID é uma chave de persistência: metadados adicionados depois devem conservar
o ID atribuído na primeira construção.

A entrada atual é uma ISO9660 de setores de 2048 bytes com `SYSTEM.CNF` e
ELF32 MIPS little-endian na raiz. A inspeção aceita variações de caixa,
espaços e barras em `BOOT2`; o build usa o nome validado, sem reinterpretá-lo
por `sed`. A seleção é transmitida pelos adaptadores normal e GS nativo;
fontes e arquivos da ISO permanecem intactos. [Regressão](evidence/generic-boot-binding.json).
Boot em subdiretório, outros formatos de imagem e a cobertura de loaders,
ELFs secundários ou código carregado durante o jogo exigem evolução e testes
próprios. A identificação genérica não demonstra que esses caminhos funcionam.

`build` aceita esse perfil diretamente. Para o GS nativo:

```sh
./ps2-reloaded build-gs auto share/gs-source/pcsx2-source.tar.gz --iso "/caminho/jogo.iso"
./ps2-reloaded run <game_id> --native-gs
```

O build retorna `game_id`; informar um ID explícito conserva a checagem de
correspondência com a ISO. `run` usa as opções conhecidas ou escala 1× quando
não há perfil, reutilizando o receipt/AOT existente. Faltas de código e paradas
continuam observáveis. A prova própria valida o caminho Mac/Metal e a
reutilização do AOT; o smoke compartilhado exige catálogo vazio. Compatibilidade
real depende do jogo/edição/alvo. [Evidência](evidence/generic-iso-profile.json).

## Pré-verificação Windows

O workflow `windows-native` usa as ferramentas já instaladas no runner
Windows x86_64 no perfil `windows-2022`/VS2022, com LLVM e STL compatíveis.
`scripts/windows_probe.ps1` registra compilador/SDK, versões
e hashes; compila `tests/windows_device.cpp`, confere PE32+ AMD64 e executa
um teste explícito de fila/fence D3D12 sobre WARP. Não instala ferramentas.
As fontes usam LF por `.gitattributes`, preservando fingerprints entre checkouts.
A mesma execução compila a CLI Rust em release com `Cargo.lock`, usando os
mesmos diretórios de cache de `scripts/cargo.sh`. Confere PE32+ AMD64 e executa
os snapshots e os testes de CLI compartilhados: leitura de ISOs sintéticas,
caminhos com Unicode/espaços, metadados inválidos e ausência de builds. O leitor
ISO vem do runtime fixado. Os relatórios vinculam o `.exe`, lockfile e revisão
do leitor; as fixtures somente leitura são preservadas durante as verificações.
A pré-verificação exercita a extração e a reutilização do cache de uma
dependência ZIP com um `tar.exe` incompatível no caminho de ferramentas.
A ajuda apresenta o comando canônico `ps2-reloaded` nos três sistemas; no
Windows, o arquivo compilado tem a extensão `.exe`. O verificador Rust usa
o parser PE do SDK para conferir PE32+ e a arquitetura da CPU, com leitura de
headers limitada. Os formatos Mach-O e ELF preservam seus leitores existentes;
reconhecer a arquitetura não certifica execução ou compatibilidade do jogo.

O supervisor de ferramentas usa um Job Object privado no Windows. O processo
nasce suspenso, entra no job e só então sua thread principal é liberada. Assim,
filhos como Ninja e Clang pertencem à mesma árvore desde a primeira instrução.
Cancelamento e prazo encerram o job, aguardam a raiz e conferem zero processos
ativos. Depois que a raiz do build do GS ou do AOT termina com sucesso, o
supervisor pode encerrar `vctip.exe` quando ele é o único processo ativo no job.
O caminho canônico da imagem deve corresponder ao executável instalado ao lado
do linker selecionado em uma instalação registrada no Visual Studio Installer.
A resolução reconhece caminhos curtos 8.3. A compilação do componente GS no
Windows tem prazo de 1.200 s.
O build só prossegue após o auxiliar encerrar e o job esvaziar. Outros processos
residuais causam falha e limpeza do job. Os handles ficam sob RAII, com
encerramento do job ao fechar o último handle como proteção adicional. Os grupos
de processos Unix mantêm seu contrato existente.

A extração do código-fonte GS no Windows tem um prazo de 180 s. O
processo extrator ainda rodava na marca de 75 s na VM C833. A preparação
tenta remover sua pasta temporária após sucesso, erro ou cancelamento. O
`extract.log` fica no cache, e a árvore de fontes é publicada após a
verificação do inventário. [Medição C833](evidence/windows-gs-source-extraction-c833.json).

Rust 1.100 é o mínimo para usar `ChildExt::main_thread_handle` estável. A CI
Windows usa a instalação existente; Linux fixa a mesma versão. Os testes nativos
cobrem conclusão normal, status de erro, cancelamento, prazo, raiz que abandona
um neto. Também conferem o auxiliar selecionado, um homônimo em outro caminho,
um processo adicional e o cancelamento durante a drenagem. Handles obtidos com
os processos vivos comprovam que todos encerraram quando o supervisor retorna.
O ensaio C739 usa `PS2_RELOADED_TEST_SHORT_HELPER_PATH=1` para exigir o caminho
8.3 na imagem do processo de teste antes de verificar seu encerramento.
[C739](evidence/windows-msvc-short-helper-c739.json).

A preparação do componente passa pela mesma API Rust usada no build:

```sh
scripts/cargo.sh run --locked -p ps2-reloaded --example prepare_gs_source -- . caminho/pcsx2-source.tar.gz
```

No Windows, execute o exemplo compilado `.exe` com os mesmos dois argumentos.
Essa etapa obtém o arquivo de fontes fixado em `native/gs_wgpu/source.json`.
A API confere o SHA-256 do arquivo, o inventário original completo e a árvore
ativa derivada; rejeita diferenças em vez de sobrescrever o cache. Duas
execuções verificam preparação fria, reutilização e preservação das fontes.
A escrita do cache usa a contagem de links do handle Win32; um teste nativo
confere rejeição de hardlinks e fechamento do handle. Ferramentas externas
recebem um ambiente explícito com caminhos temporários privados e variáveis
necessárias do Windows/MSVC/SDK, incluindo a arquitetura nativa consultada
pelo CMake. O preparador não compila ou inicializa o GS.

As bibliotecas do GS Windows são construídas pelo mesmo adaptador Rust:

```sh
scripts/cargo.sh run --locked -p ps2-reloaded --example prepare_gs_windows -- --pins
# No prompt x64 do MSVC, com os sete archives fixados já obtidos:
prepare_gs_windows.exe . caminho/archives
```

`gs_windows` em `third_party/pins.toml` fixa versões, archives, inventários e
opções das sete fontes originais. O build usa CMake/Ninja fora da fonte,
clang-cl e SDK instalados, link estático e runtime C `/MD`. A receita desativa
utilitários, testes e downloads opcionais dos projetos. JPEG usa NASM instalado
quando disponível; o modo SIMD escolhido fica explícito no receipt.
Fontes, arquitetura nativa, ferramentas/headers selecionados do SDK, opções, arquivos do probe e
prefixo instalado são vinculados por hash. O prefixo contém os notices originais.
Reutilização verifica seu inventário completo; alterações são recusadas.

O probe chama APIs reais de zlib, PNG, JPEG, FreeType, zstd, WebP e DirectX-Headers.
Confere roundtrips próprios, formatos/ABI e os nove imports estáticos dentro do
prefixo. Os comandos C/C++ gerados são conferidos quanto a `/MD`. A CI exige
execuções fria/aquecida, preservação do cache e recusa de corrupção do mesmo
tamanho antes de iniciar ferramentas. Esse gate prepara dependências; não
compila ou inicializa o frontend GS/D3D12.

O componente gráfico pode ser preparado separadamente no mesmo prompt:

```text
prepare_gs_windows.exe --component . caminho/pcsx2-source.tar.gz caminho/archives
```

Rust reutiliza o prefixo verificado e seleciona as unidades Windows do GS,
WIL, D3D12MemAlloc e o `FastJmp.asm` original com MASM instalado. O receipt
vincula os onze recursos HLSL originais, objetos/exports, arquitetura AMD64 e
runtime C `/MD`. Nenhuma CPU convidada participa desse componente.

O host de testes não fornece scheduler de CPU nem serviços opcionais do
aplicativo original; chamadas inesperadas encerram o teste. Essa camada
não é vinculada ao host completo dos jogos.

No Windows, a árvore ativa usa um caminho privado mais curto, identificado
por um SHA-256 completo que vincula arquivo original e adaptações. A
verificação integral do inventário permanece a mesma.

A seleção de WARP nos testes compara o LUID de `EnumWarpAdapter` com o
adapter e o device ativos, usando os nomes diferenciados pelo GS original.
O nome exibido sozinho não distingue adapters duplicados.

A CI passa a exigir o device original sobre WARP explicitamente identificado:
GIF/desenho/FIFO literais, planos físicos de profundidade/stencil, alinhamento,
alfa de destino e estados 1×/4× retomados em processos novos. O build aquecido
preserva os arquivos estáticos. A memória VRAM do host usa quatro aliases do
mesmo mapeamento de 4 MiB; um executável próprio confere todos os bytes,
fechamento de handles/reservas e rollback após falhas em cada posição de mapa.
Esses testes não homologam jogos, GPU física, áudio ou FPS no Windows.

Os checks de preparação de fontes/dependências não iniciam GS ou CPU convidada. O `.exe`
da CLI é o orquestrador; o builder e o executável de jogo GS/D3D12 permanecem
pendentes. A suíte unitária Rust completa também mantém qualificação própria
no Windows. O host AOT completo e os jogos precisam de seus próprios testes;
este workflow ainda não produz um pacote de jogo Windows.

### Geradores EE/VU no Windows

No mesmo prompt x64 do MSVC, com Clang e SDK instalados:

```text
prepare_gs_windows.exe --recompilers .
```

O checkout PS2 Web preserva LF com `core.autocrlf=false` no comando Git;
a CI limita essa opção ao step de checkout. Os hashes de preimage continuam
exatos, sem conversão de fontes durante a adaptação.

O builder compila os targets `eerecomp` e `vurecomp` originais. Fontes ficam
em cópia própria; a adaptação EE existente conserva preimage/resultado. O
cache fica em `.work/native-tools/windows-x86_64/<revisão-do-gerador>/`, com
executáveis `.exe`, arquitetura AMD64 e comandos configurados com `/MD`.
Ferramentas/SDK, receita, fontes preparadas e executáveis são vinculados no
receipt. Uma árvore com links é recusada antes de iniciar o CMake.

A reutilização confere os inputs e binários; com a mesma identidade, dispensa
CMake/Ninja. Mudanças de mesmo tamanho nas fontes ou executáveis são
recusadas antes de qualquer rebuild. Mac e Linux conservam seus caminhos.

A CI prepara o cache frio/aquecido, testa aliases de executável/CMakeCache
e executa os geradores com entradas próprias. Compara três arquivos EE e
dois VU completos com a [referência](../tests/fixtures/recompiler-contract.json).
EE escreve em modo binário; o modo texto original do VU usa CRLF no Windows,
com hashes brutos próprios, sem normalizar a saída observada. O controle de
chave VU inválida deve emitir zero programas. Usage e ELF inválido mantêm
seus códigos de saída. Isso valida preparação e emissão de código; o host
AOT completo, execução do código gerado e jogos Windows mantêm aceite próprio.

### SDL2 do host no Windows

```sh
prepare_gs_windows.exe --sdl-pins
prepare_gs_windows.exe --sdl . caminho/archives
```

O segundo comando usa o mesmo ambiente x64 MSVC/Clang acima. A receita
`sdl_windows` fixa o mesmo commit SDL2 2.32.10 do host Mac/Linux. Reutiliza o
extrator, inventário, compiladores e supervisor de processos do GS Windows;
compila `/MD` e instala somente no prefixo privado. O inventário conserva os
bytes originais de 1.757 arquivos; dois links de projetos Android ficam
explicitamente excluídos. A fonte fica em `<SHA-256 completo>/src`, evitando
repetir o nome longo do arquivo nos caminhos de dependências do compilador.
Nenhum código SDL é adaptado.

A CI exige build frio/aquecido, reutilização sem CMake, preservação dos
artefatos e recusa de corrupção/aliases antes de ferramentas externas.
O executável próprio vincula `SDL2::SDL2-static` desse prefixo. Confere
eventos/janela dummy, 16 botões, seis eixos e nove posições de direcional
virtual, além de dois ciclos reais de abertura, callbacks PCM estéreo,
pausa/retomada e fechamento do áudio dummy. O receipt vincula fontes,
headers, biblioteca, ferramenta e executável. Isso prepara a dependência
do host; jogo AOT completo, janela nativa e AV/controle físicos conservam
seus gates.

### Prova do host AOT Windows

```sh
windows_iso_proof.exe PROJECT GS_ARCHIVE DEPENDENCY_ARCHIVES OWN_ISO NO_VU_ISO STATE_DIRECTORY CLI [SPU2]
```

Exemplo de desenvolvimento para ISOs próprias, usado pela CI. O mesmo núcleo
`gs_direct` mantém a descoberta original de entradas EE, módulos, overlays e
programas VU; o compilador e o runtime continuam sendo os existentes. Git Bash
é localizado na instalação do Git para Windows; CMake/Ninja/Python vêm do
ambiente MSVC x64 conferido. Execute a preparação/build em um Developer Command
Prompt x64, com LLVM/Windows SDK e Git, Python, CMake e Ninja disponíveis.
A construção usa as bibliotecas GS e SDL estáticas verificadas. As fontes são cópias privadas, com composição de patches validada
antes de escrever. Mac/Linux conservam seu staging. O modo público Windows
usa `build-gs auto GS_ARCHIVE --iso ISO --dependency-archives ARCHIVES`, seguido
de `verify/run GAME_ID --native-gs`; os archives são as dependências fixadas
do GS e SDL. Sem a opção, o comando recusa antes de inspecionar a ISO ou criar
staging. Importar um AOT legado continua restrito ao Mac. O build Windows usa
`<stage SHA-256 completo>/b`, sem repetir o ID do jogo no caminho dos objetos.
O orçamento CMake de 240 caracteres deixa espaço para o hash de nomes e
mantém a montagem das bibliotecas dentro do limite das ferramentas nativas;
isso não muda nomes guest, fontes EE/VU ou arquivos persistentes.

As adaptações Windows tratam `.exe/.lib`, caminhos nativos, metadados Python
CRLF consumidos por Bash, telemetria de processo e HWND. A ISO conserva seu caminho Windows nas chamadas ao Python e ao runner nativos. Um manifesto de
processo define UTF-8; a bancada inclui nomes com espaço, apóstrofo e acentos.
A seleção explícita `PS2_GS_ADAPTER=warp` procura o LUID de `EnumWarpAdapter`
por meio dos nomes originais do GS e confere o dispositivo criado. A seleção
normal continua no backend original. Snapshots Windows usam famílias 22/23
por mixer; estados de outras ABIs são recusados. O host conserva o caminho
completo para carregar o ELF e passa seu nome ao boot guest; assim, `D:\...`
não é confundido com um dispositivo PS2. A canonicalização `cdrom0:` original
permanece no runtime. A prova compara o `argv[0]` observado pelo MIPS.

A prova exige os dois mixers, geração EE/VU observada, leitura FIFO literal,
controle sem MSCAL, execução 1×/2× sem fallback VU, estados inteiros contínuos/
retomados e janela Win32 normal/com aquecimento usando áudio dummy. O exemplo
chama a CLI real, publica o receipt e executa o runner e os recursos registrados.
Exige recusa de corrupção do executável/origem/HLSL, preservação do perfil após
interromper o Job de um rebuild durante o preparo nativo, cache por SHA/mtime
e escala padrão independente do ambiente herdado. Snapshots usam os argumentos
originais do runner registrado. O fluxo público passou na CI Windows nativa
com os dois mixers; jogos comerciais, dispositivos físicos, FPS e pacote
mantêm seus gates. O [ciclo incremental direto](#continuação-do-perfil-nativo-direto)
usa `--native-gs`; sua prova atual é Mac, com execução Windows ainda aberta.
O novo diagnóstico por
alvo tem [contrato próprio](#diagnóstico-das-ferramentas); sua qualificação
Windows/Linux acompanha os gates nativos.
[Evidência e limites](evidence/windows-aot-host.json).
As observações brutas de memória, estados e código emitido não são normalizadas.

Na prova própria Windows, `PS2_RELOADED_NATIVE_TRACE=1` ativa o trace do Bash no log privado de build. O fluxo normal não ativa esse diagnóstico; falhas conservam o status real do processo.

No Windows, o supervisor abre logs com permissão de escrita e posiciona no fim antes de entregar os handles ao processo supervisionado. Isso conserva o conteúdo anterior sem usar um handle restrito a append. A CI compara ambos os modos no mesmo Bash instalado e exige stdout/stderr de comandos inline/scripts e o status não zero original.
