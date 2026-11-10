# Auditoria técnica — 2026-11-04

**Português (Brasil)** · [English](en/research.md)

## Decisão inicial

O menor caminho verificável para GoW II em Apple Silicon é **reutilizar o
recompilador e o runtime do PS2 Web Recomp**, com o núcleo portátil do REA
Launcher SDK na CLI Rust. Em 10/11 o usuário determinou usar essa mesma base
para GoW I, com recompilação própria de EE/VU e saves separados. A escolha
inicial de um adaptador PS2Recomp/KIexster foi substituída: eles permanecem
referências, sem importar ABI, renderer ou overrides. Não vamos criar um
compilador ou renderizador novo.

Esta decisão precedeu a implementação do adaptador. O build inicial ARM64
de `eerecomp`, `vurecomp` e `ps2runtime` com Apple Clang 21 está nos logs
`evidence/native-configure.log` e `evidence/native-build.log`. Depois, GoW II
SCUS_974.81 executou menus, introdução e combate curto no M4. O escopo e os
limites da validação atual estão em `compatibility.md`.

Em 5/11, o nome oficial passou a **PS2 Reloaded** (`ps2-reloaded` na CLI).
RE também remete a engenharia reversa. A meta aceita é igualar/superar
as referências em capacidades comparadas, preservando KISS e o reuso do
runtime, com resultados medidos antes de declarar superioridade.
O diagnóstico posterior de cadência nativa, referências Apple/wgpu e
correções próprias C10/C11 estão em [native-cadence.md](native-cadence.md).

## Matriz de decisões

As seis fontes suplementares enviadas durante a execução estão em
[`additional-upstreams.md`](additional-upstreams.md), com revisões, fontes
consultadas e decisões de reuso. Não substituem a validação local do runtime.

| Componente | Projeto | Decisão | Evidência e motivo |
|---|---|---|---|
| Launcher | REA Launcher SDK | REUSE/ADAPT | `crates/rea-launcher` só depende de sha2 por padrão; hashing, escrita atômica, paths, locks e logs portáteis. Usar o núcleo, sem Win32/egui. |
| Recompiler GoW II | PS2 Web Recomp | REUSE | `recomp/{analysis,codegen,r5900,elf}.cpp`; já alimenta o runtime e seus testes sintéticos. |
| Recompiler GoW I | PS2 Web Recomp | REUSE | Mesmo `eerecomp` e pipeline de descoberta de GoW II; recompilar o ELF de GoW I no ABI desta base. |
| Native runtime GoW II | PS2 Web Recomp | REUSE/ADAPT | `CMakeLists.txt`, `host/main.cpp`, `host/window.cpp`: executável nativo, SDL2, wgpu-native estático, frameworks Metal no Apple. |
| GoW I | KIexster/Waffle565 | REFERENCE | Fontes e diagnóstico histórico preservados; o usuário escolheu PS2 Web Recomp para a integração. |
| Gráficos | Runtime existente | REUSE/ADAPT | GS, rasterizador e WGSL existentes; AA1 geral C6, composição PCRTC C15 e precisão dos pesos de textura C16. Implementações próprias no runtime existente; rascunhos C6/C15/C16 em [CONTRIBUTIONS](CONTRIBUTIONS.md). Ver [composição](gs-pcrtc.md) e [sampler](gs-texture-filter.md). |
| Áudio | Runtime existente | REUSE | IOP/SPU2 e callback SDL existentes, sem novo mixer. |
| Input | Runtime existente | REUSE/ADAPT | Backend SDL e parser existentes; C14 prioriza o controle conectado, C17 compõe os analógicos nos scripts e libera a entrada ao fim. Rascunhos C14/C17 em [CONTRIBUTIONS](CONTRIBUTIONS.md); [testes](input.md). |
| Saves | Runtime + SDK | REUSE/ADAPT | `--memcard` e caminhos persistentes por jogo/revisão; C12 segue o contrato fsx do SDK para commit completo, retry e shutdown. Oito casos sintéticos e primeiro ciclo real GoW II salvar/carregar em processo novo passaram; demais pontos pendentes. Ver [memory-cards.md](memory-cards.md). |
| Testes referenciais | PCSX2 | REFERENCE | Fixture AA1 independente e capturas pós-composição do v2.8.2 já instalado; 4.096 valores UV/STQ próprios. Sem nova instalação ou dependência do executável final. Replay completo/campanha continuam pendentes. |
| Análise | morluto/rea + Ghidra | REUSE como ferramenta | CLI/MCP com integração Codex e bridge Ghidra/MIPS; sem alterar MCP global nem instalar tudo antes de existir um problema concreto. |
| Identidade da ISO e bridge de processo | Adaptador Rust | IMPLEMENT | Cola necessária entre SDK, manifest TOML e comandos existentes. |
| MIPS→LLVM próprio / Metal próprio | Implementação nova | DISCARD | Duplicariam componentes já encontrados, sem evidência de necessidade. |

## Respostas de arquitetura

1. **Runtime mais completo:** não há uma medida universal validada. PS2 Web
   Recomp reúne EE recompilado, VU, GS, DMA, IOP, SPU2, input e memory card no
   mesmo pipeline. KIexster/Waffle possui mais especialização demonstrada em
   GoW I. Nada nesta auditoria certifica uma campanha completa.
2. **Mais código original de GoW:** KIexster documenta 6.414 funções de GoW I
   e fornece mapa/config/overrides. PS2 Web recompila o ELF de GoW II fornecido
   localmente; a ISO SCUS_974.81 gerou 118 unidades EE. Unidades de tradução
   não equivalem à contagem de funções nem permitem comparar compatibilidade.
3. **ARM64:** o build local do PS2 Web recompilou compiladores e runtime em
   ARM64. O CMake de PS2Recomp detecta ARM64 e busca sse2neon v1.9.1; isso é
   intenção de portabilidade, não evidência de build desse runtime em macOS.
4. **Menor integração:** PS2 Web para GoW II, porque fornece o runner e o
   pipeline de descoberta de chamadas indiretas e microprogramas VU juntos.
5. **Incompleto:** cobertura de cenas além do combate inicial e de chamadas
   indiretas; VU nativa depende dos programas capturados; campanha, saves,
   timing e áudio ao longo do jogo precisam de testes reais. KIexster lista filmes com falhas
   e campanha pendente em `docs/estado/datos.toml`.
6. **x86:** PS2Recomp gera intrinsics SSE (`__m128`, `_mm_*`) com caminho
   sse2neon; KIexster tem build MSVC/PowerShell e módulo GS DX11 opcional.
   `host/profile.cpp` do PS2 Web só entra no Linux x86_64; não no Apple.
7. **SDK:** identify/SHA-256, patch transacional, paths/check_separate,
   fsx/whole-file swap, cfg/ini, runtime sync, saves/Mirror, ledger, log,
   instance lock, helpers de Wine, UI opcional, packaging e workflows.
   `rea-play.sh` fica em **shell/**, não na raiz. O SDK está em v0.4.2.
8. **macOS:** SDL **2**, wgpu-native aarch64, CMake/Ninja locais, seleção de
   Clang com C++20/format, linker Metal e adaptação de Bash 3.2. O uso de
   `${source_path,,}` e arrays vazios com `set -u` no port.sh não é portátil
   no Bash padrão Apple. Preservar lógica de exploração, overlays e VU do
   script em uma cópia privada com ajuste mínimo de shell.
9. **Licenças:** SDK MIT OR Apache-2.0; PS2 Web MIT; PS2Recomp e KIexster GPL-3.0;
   REA MIT; SDL zlib; wgpu MIT/Apache. As licenças ficam separadas. Referenciar
   código GPL não significa incorporá-lo no binário MIT. A referência histórica
   PS2Recomp/KIexster exige GPL se incorporada; a base atual de ambos os jogos
   é PS2 Web MIT. Código derivado dos jogos permanece privado. Shipwright não fornece licença raiz detectável nesta
   revisão: referência de arquitetura apenas, nenhum código incorporado.
10. **Caminho para gameplay:** SDK CLI → identificar ISO/ELF → pipeline
    nativo já existente → descobrir entradas/overlays → compilar VU capturada
    → runner SDL/Metal. Primeiro testar o mesmo caminho com fixture própria.

## Limites das demonstrações upstream

[PS2 Web README](https://github.com/snuri00/ps2-web-recomp/blob/e026b971324068773eed88bf502437de9e581b6b/README.md)
relata menus e combate de GoW II **no Chrome**. O runner nativo existe no
código. Essa combinação não prova gameplay local em ARM64. A
[issue 39](https://github.com/snuri00/ps2-web-recomp/issues/39) relata código
não traduzido em uma edição `SCAJ_974.81` no Intel Mac: arquitetura e revisão
do jogo devem ser registradas separadamente. Não importar os benchmarks do
README como medidas desta máquina.

[KIexster](https://github.com/KIexster/god-of-war-recomp/blob/2d3c91dc173727058073c267bbfb27b3dab703a1/docs/estado/datos.toml)
registra menu, barco e combate, com renderizador derivado de
[Waffle565](https://github.com/Waffle565/God-Of-War-Native-Port). A revisão
fixada e a sequência de patches são parte da integração: código gerado não
está pronto para ser transferido ao ABI de PS2 Web. Os assets e o ELF devem
ser fornecidos pelo dono do jogo. A campanha continua pendente upstream.

## REA: projetos distintos

`morluto/rea` está ativo: pacote `rea-agents` 6.8.0, MIT, CLI e MCP, bridges
Hopper/Ghidra/IDA e setup para Codex. `bridge/ghidra/ReaGhidraMipsSoftFloat.java`
é evidência de tratamento MIPS. Isso não garante semântica específica R5900;
a linguagem/loader PS2 do Ghidra deve ser validada no binário concreto.
`ReverseEngineeringAI/Reverse-Engineer-Anything` retornou HTTP 404 tanto no
GitHub quanto na API em 2026-11-04. Não podemos determinar sua licença,
atividade ou relação histórica, nem afirmar que é o mesmo projeto.

## Outros projetos e práticas reutilizadas

Os sete launchers do Akita foram consultados por revisão fixa, arquivos Cargo,
fontes e amostras de issues/releases. Eles convergem no SDK v0.4.2; detecção
por hash e patches ficam específicos por jogo. Screamer usa hooks Rust dentro
do DOSBox em vez de reimplementar os jogos; DOSBox não é adequado ao PS2.
O helper Wine e os módulos Win32 não entram nesta CLI macOS. O foco inicial
CLI, o uso dos scripts upstream e a ausência de presets gráficos seguem o
pedido explícito, que prevalece sobre as receitas de produto Windows do SDK.

N64Recomp separa tradutor e runtime e oferece overrides; usar como referência
de testes/ABI, sem dependência MIPS N64. OpenCMR2 é um port específico, não um
compilador reutilizável para PS2. Shipwright extrai assets e separa o host por
libultraship; não transferir gameplay. Play! separa executor EE, VU e GS e é
referência de hardware/JIT, não o caminho estático escolhido. PCSX2 permanece
referência diferencial. Ghidra tem processador MIPS, mas PS2 exige avaliar
extensões. LLVM/Clang já é o compilador de C++ do host; não criar backend.
O runtime escolhido usa SDL2 e wgpu-native: SDL3/main e wgpu/main foram
auditados como contexto, **não** usados como dependências flutuantes.

Os artigos do Akita de
[29/10](https://akitaonrails.com/2026/10/29/brincando-de-pc-ports-com-colin-mcrae-1/)
e [02/11](https://akitaonrails.com/2026/11/02/consertei-varios-jogos-de-corrida-antigos-usando-ia/)
foram lidos; o primeiro abriu ao seguir o link do segundo, após falhas de
abertura direta. Aplicam-se identidade exata, mudanças nas interfaces do jogo,
reuso de fixes, infraestrutura compartilhada e medição de timing. O primeiro
artigo descreve a deriva de uma reconstrução de gameplay para código plausível
sem equivalência e separa apresentação de 60 fps do tick original de física.
Isso reforça a decisão de preservar o código do jogo e validar sua semântica.

## Escopo e rastreabilidade da auditoria

`evidence/upstreams.json` registra commits, refs de branches/tags, licenças
detectadas, hashes dos arquivos fonte consultados, amostras de issues/PRs e
feeds de releases dos 22 repositórios solicitados. As amostras não são uma
revisão integral de toda a história. Um 404 de arquivo significa evidência
ausente; caminhos de fontes foram complementados após inspecionar Cargo.
`third_party/pins.toml` define as revisões de build; as revisões de referência
ficam no inventário, sem introduzir dependências desnecessárias.
## Identificadores de disco

A base `bin/resources/GameIndex.yaml` de PCSX2 em
`1ccd6a8dc3574771c138849039d71951a3a1c175` identifica `SCUS-97481`
como God of War II NTSC-U e `SCES-54206` como PAL-M6. Esses seriais se
normalizam para os BOOT2 `SCUS_974.81` e `SCES_542.06` do manifest; o hash
do arquivo consultado está no inventário. `SCAJ_974.81` é observado na issue
39 do PS2 Web. Reconhecimento de título não importa a classificação de
compatibilidade de outro emulador.

## Verificação local de fontes

Na repetição do bootstrap, `git status` e leituras completas de blobs SDL2
ficaram bloqueados nesta sessão. A causa da E/S não foi determinada; leituras
limitadas novas dos mesmos arquivos completaram. O bootstrap confere os
commits e o SHA-256 do artefato wgpu. A auditoria opcional de todos os blobs,
`python3 scripts/fetch_upstreams.py --verify-sources`, fica separada da
preparação normal. O adaptador ainda recusa alterações rastreadas no runtime
antes de compilar. Os diagnósticos presos desta sessão foram encerrados por
PID; não houve reset ou mudança na configuração Git do usuário.

O macOS também encerrou CMake com `Taskgated Invalid Signature` (relatório
`cmake-2026-11-04-201355.ips`), embora a assinatura Kitware passasse na
verificação em disco. A cópia local foi desvinculada de eventuais hard links,
guardada em backup e assinada ad hoc. O bootstrap reproduz essa normalização
em `.tools`; não usa certificado de distribuição ou muda ferramentas globais.

## Revisão complementar de M3 — 9/11/2026

O primeiro ciclo real de save e a revisão selecionada da referência MIT
`exoteric33/ps2-native-recomp` estão registrados em [gow2-m3.md](gow2-m3.md)
e [additional-upstreams.md](additional-upstreams.md). O relato upstream de
campanha não substitui teste local. Reverb ausente na base fixada e overflow
sintético no caminho da referência exigem investigação própria; nenhum
runtime/pin foi trocado ou código importado nesta rodada.

## Início M4 e bloqueio de plataforma — 10/11/2026

Registro histórico da referência descartada como caminho de integração;
a decisão posterior de usar PS2 Web para os dois jogos está ao fim desta página.


A base separada PS2Recomp `c5a9d025...` e KIexster `2d3c91dc...` agora está
fixada em `third_party/pins.toml`. A CLI Rust prepara a pilha de 40 patches
sem executar PowerShell e compila apenas o contexto GS upstream inalterado.
Seu próprio código retornou EGL de Linux indisponível no Mac; CGL retornou
OpenGL 4.1/GLSL 4.10, abaixo dos shaders 4.30 usados nesse backend. O gate
registrado em [gow1-m4.md](gow1-m4.md) não constitui runner ou gameplay.
A preparação da pilha não aprova todos os overrides/ajustes de relógio para
futura integração; eles permanecem sujeitos à preservação da lógica original.

O fonte GS compilado mantém notice GPL-3.0 e origem LightVelox `ac9efa070638ad3b3accd284de6f898d5ab271d1`.
O [README atual do Waffle](https://github.com/Waffle565/God-Of-War-Native-Port#credits-and-license)
explicita que sua branch runtime mantém GPL-3.0. Não foi importado outro
renderer ou código GPL para o binário GoW II/CLI. [Licenças](../THIRD_PARTY.md).

## Direção corrigida pelo usuário — 10/11/2026

GoW I deve usar **PS2 Web Recomp → wgpu → Metal**, aproveitando a base
que funcionou com GoW II. O pedido substitui a escolha anterior de
PS2Recomp/KIexster e a investigação de camadas OpenGL. Não há mistura de
ABIs: o próprio `eerecomp` escolhido traduz novamente o ELF original de GoW I.
O `port.sh`, as correções gerais e o renderer são compartilhados; código
recompilado, receipts e saves ficam por jogo. O probe OpenGL e seus pins
foram retirados da integração, mantendo a evidência histórica.

O README atual de [exoteric33/ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp)
relata GoW I entre os títulos que executaram nessa família PS2 Web. É uma
pista de viabilidade, não validação local nem motivo para trocar o pin.
A primeira execução local na base fixada já compilou e percorreu 3.600
frames em Metal, sem importar código da referência. [Resultado M4](gow1-m4.md).

## Fechamento funcional M4 e apresentação C18 — 10/11/2026

O controle final GoW I chegou ao gameplay inicial em 9.001 frames com 500
entradas VU. Isso fecha a integração funcional original; a matriz mantém
saves reais, áudio prolongado, input físico, timing/fidelidade e campanha
como verificações por jogo. [Plano atualizado](master-plan.md).

A linha horizontal da queda foi reproduzida na política de apresentação:
o Metal anuncia FIFO/Immediate, e a base escolhia Immediate. Nossa correção
geral prefere Mailbox anunciado ou FIFO; seis regressões, imagens/ciclos
internos iguais e confirmação do usuário sustentam o resultado. A comparação
no PCSX2 existente foi qualitativa sobre saída GS nativa; não certifica o
decoder IPU. [C18](gs-vsync.md). Sem código importado de outras bases.
