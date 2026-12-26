# Distribuição

**Português (Brasil)** · [English](en/distribution.md)

A M7 prepara candidatos nativos para macOS ARM64, Linux x86_64 e Windows x86_64.
Cada candidato contém a
CLI release, fontes publicáveis do projeto, manifests e notices das crates
resolvidas para o alvo. Não contém ISOs, BIOS, código gerado dos jogos,
executáveis dos jogos, cards ou caches do desenvolvedor.

## Instalar a prévia técnica

[Pacotes e SHA256SUMS da v0.1.0-preview.1](https://github.com/eventanilha82/ps2-reloaded/releases/tag/v0.1.0-preview.1)

| Plataforma | Pacote | Perfil |
|---|---|---|
| macOS ARM64 | ZIP | Metal. Plataforma de referência para GoW I e II. Assinatura local ad hoc, sem Developer ID ou notarização. |
| Linux x86_64 | TAR.GZ | Vulkan. Experimental, com validação de VM por revisão. |
| Windows x86_64 | ZIP | Direct3D 12. Experimental, com validação de VM por revisão. |

Os três pacotes locais da prévia usam a revisão `70de457`. O ZIP macOS
passou na extração isolada, na conferência da assinatura ad hoc e na CLI. O
TAR.GZ Linux passou na extração limpa, no reparo e na fixture sintética em
Vulkan/Lavapipe a 1× e 2×. O ZIP Windows passou na extração, na CLI e
no reparo na VM x86_64. A homologação de GPU e áudio físicos
nas duas plataformas experimentais segue na M8.
[Arquivos, hashes e testes](evidence/technical-preview-packages.json).

A CLI do mesmo ZIP usa o comando `run` para reabrir os dois caches em
Metal 1× e 2×. Cada rodada completa 120 quadros sem janela, com áudio
dummy e cartões de teste intactos.
[C1278](evidence/macos-metal-preview-scales-c1278.json).

Você precisa possuir o jogo e fornecer a sua cópia em ISO. A primeira
compilação usa as ferramentas nativas do alvo e grava o resultado localmente.
O pacote já traz a CLI. Consulte os [requisitos por plataforma](#requisitos-de-cpu-gpu-e-sistema)
e mantenha o pacote extraído em uma pasta gravável.

1. Compare o SHA-256 do arquivo com `SHA256SUMS` da prévia. Use
   `shasum -a 256 ARQUIVO` no Mac, `sha256sum ARQUIVO` no Linux ou
   `Get-FileHash ARQUIVO -Algorithm SHA256` no PowerShell. Extraia o pacote
   e execute os comandos abaixo a partir da pasta extraída.
2. Prepare as dependências fixadas, faça `build` com a sua ISO e use o valor
   de `build.game_id` nos comandos `verify` e `run`. Os perfis de referência
   retornam `gow1` e `gow2`.
3. Use `run` nas próximas sessões para reutilizar o build e os saves.
   Comece em 1× e acrescente `--scale 2` no Mac se o sistema mantiver a fluidez.
4. Antes de atualizar ou reparar a instalação, preserve seus cartões de
   memória. A [verificação instalada](#verificação-após-o-bootstrap) trata
   separadamente os arquivos do pacote e os dados criados no primeiro uso.
   [Localizar os cartões](memory-cards.md).

**macOS** — Git, Python 3.11+ e Xcode Command Line Tools.

```sh
python3 scripts/package_macos.py --verify .
bash scripts/bootstrap.sh --dependencies-only
./ps2-reloaded doctor
./ps2-reloaded build "/caminho/seu-jogo.iso"
./ps2-reloaded verify GAME_ID
./ps2-reloaded run GAME_ID
```

**Linux** — Git, Python 3.11+ e o [ambiente nativo Vulkan](#requisitos-de-cpu-gpu-e-sistema).

```sh
python3 scripts/package_framework.py --verify .
bash scripts/bootstrap.sh --dependencies-only
./ps2-reloaded doctor
./ps2-reloaded build "/caminho/seu-jogo.iso"
./ps2-reloaded verify GAME_ID
./ps2-reloaded run GAME_ID
```

**Windows** — PowerShell com ambiente MSVC x64, `clang-cl`, CMake, Ninja,
Python 3.11+ e Git for Windows com Bash.

```powershell
python scripts/package_framework.py --verify .
python scripts/fetch_upstreams.py --sources-only
.\bin\ps2-reloaded.exe --project . prepare-runtime-sources
.\bin\ps2-reloaded.exe --project . doctor
.\bin\ps2-reloaded.exe --project . build "C:\Jogos\seu-jogo.iso"
.\bin\ps2-reloaded.exe --project . verify GAME_ID
.\bin\ps2-reloaded.exe --project . run GAME_ID
```

Os testes locais do ZIP Mac verificaram a assinatura ad hoc. A abertura do
ZIP baixado sob Gatekeeper ainda precisa de validação. Se o macOS bloquear
a abertura por falta de notarização, confirme a origem e o SHA-256 e siga
a orientação da Apple. Você também pode [compilar pelo checkout](../README.md#preparação-do-checkout-de-desenvolvimento).
[Suporte da Apple](https://support.apple.com/pt-br/102445).

Developer ID e notarização ficam para o canal macOS que os exigir.
[Checklist da prévia](master-plan.md#recorte-aprovado-para-a-prévia-técnica).

## Histórico de empacotamento e release

Um push à `main` aciona a CI geral e o empacotamento macOS. O workflow
Windows também roda quando o lote altera os caminhos que ele acompanha.
Linux e Windows permitem acionar candidatos com GS nativo como perfil
padrão. As execuções guardam os artefatos pelo SHA do commit. O aceite da
release exige a revisão de entrega verificada e os critérios de M6 e M7.
[Execuções no GitHub](https://github.com/eventanilha82/ps2-reloaded/actions).

| Pacote | Arquitetura inicial | Backend GS nativo | Candidato local | Artefato anterior da CI |
|---|---|---|---|---|
| macOS | ARM64 / Apple Silicon | Metal | [ZIP `e6ae57f`](evidence/macos-arm64-bootstrap-retry-c1262.json) | [ZIP da CLI base `9fcb76b`](https://github.com/eventanilha82/ps2-reloaded/actions/runs/49416265700) |
| Windows | x86_64 | Direct3D 12 | [ZIP `e6ae57f`](evidence/windows-x86-bootstrap-aligned-c1264.json) | [ZIP `9fcb76b`](https://github.com/eventanilha82/ps2-reloaded/actions/runs/49416265516) |
| Linux | x86_64 | Vulkan | [TAR.GZ `e6ae57f`](evidence/linux-x86-bootstrap-aligned-c1263.json) | [TAR.GZ `9fcb76b`](https://github.com/eventanilha82/ps2-reloaded/actions/runs/49416265382) |

Os três pacotes locais de `e6ae57f` usam a mesma árvore Git de 1.535 arquivos
e a mesma fonte fixada do GS, com os recursos de cada backend e os avisos
de licença do alvo Rust.
[Inventário dos três candidatos](evidence/windows-x86-bootstrap-aligned-c1264.json).

O C1235 recompila o ZIP ARM64 com a correção de VIF de `039a439`. A extração
isolada confere os 5.641 arquivos, a assinatura ad hoc e o reparo da receita
VIF. Pela CLI extraída, os 74 casos da fixture conferem os 2.496 bytes. A
extração com dependências fixadas passa também no MFIFO sintético em Metal
1× e 2×. Os 784 bytes esperados conferem em cada escala. O verificador do
MFIFO compara a identidade do arquivo no volume para aceitar as grafias
Unicode equivalentes do nome da ISO. [C1235](evidence/macos-arm64-vif-package-c1235.json) ·
[C1236](evidence/macos-arm64-package-metal-mfifo-c1236.json).

O C1260 usa a CLI do mesmo ZIP para atualizar os dois perfis comerciais com
o VIF corrigido. As reaberturas em Metal 1× e 2× repetem os ciclos por jogo.
Em processos novos, GoW I carrega o save do balcão de Atenas e GoW II carrega
o slot 10 de The Hand Cavern, escrito no PCSX2. Os cartões de teste permanecem
intactos. [C1260](evidence/macos-arm64-retail-save-reopens-c1260.json).

O C1270 usa o produtor padrão e uma extração isolada para verificar o
relógio de áudio no host Metal. Os dois runtimes gerados pela CLI reabrem
os caches em 1×/2× e carregam os saves de teste. A validação em janela
usa os executáveis desse ZIP de engenharia, identificado pela revisão
base e pelo hash do diff. [C1270](evidence/macos-metal-package-pacing-c1270.json).

O ZIP ARM64 `e6ae57f` conclui o bootstrap após uma falha no download de
uma dependência. Em uma extração nova no Mac preparado, o teste usa
espelhos Git locais com rede externa bloqueada. A segunda tentativa prepara
os três commits fixados e reaproveita o primeiro checkout. O launcher e os
insumos GS/Metal coincidem com os do C1235.
Após o bootstrap, a CLI compila a ISO sintética de MFIFO e confere os
784 bytes esperados em Metal 1× e 2×, com cache e cartão preservados.
[C1262](evidence/macos-arm64-bootstrap-retry-c1262.json).

O TAR.GZ Linux C1263 usa os mesmos 1.535 arquivos versionados do ZIP ARM64
`e6ae57f`. A instalação Debian amd64 sem disco confere 1.636 arquivos e
repara a CLI. A atualização a partir do C1238 preserva os marcadores de
save e cache. O bootstrap retoma após falha no segundo espelho Git local
e confere os três commits fixados. Em Debian amd64 sob Rosetta, a ISO
sintética de MFIFO confere os 784 bytes esperados em Vulkan/Lavapipe a 1×
e 2×, com áudio dummy.
[C1263](evidence/linux-x86-bootstrap-aligned-c1263.json).

O C1264 gera o ZIP Windows x86_64 de `e6ae57f` com MSVC em uma VM offline.
O build incremental reaproveita o launcher do C1244, com o mesmo SHA-256.
Em uma VM limpa, a CLI abre sem elevação e a extração e o reparo conferem
1.643 arquivos. A atualização desde C1244 recusa o manifesto misto,
reabre o predecessor após restaurar o manifesto anterior e preserva os
marcadores de save e cache. O pacote seleciona Direct3D 12 por padrão.
[C1264](evidence/windows-x86-bootstrap-aligned-c1264.json).

Em Windows x86_64 sob QEMU TCG, a sonda MFIFO do ZIP anterior C1244 atingiu o
limite de compilação de 360 s no C1257 e o limite de diagnóstico de 900 s
no C1259. O primeiro ensaio ligou o executável de descoberta, cujo log
ficou vazio. O segundo parou antes do link. O aceite em Direct3D 12/WARP a
1× e 2× segue pendente para o ZIP atual.
[C1257–C1259](evidence/windows-x86-warp-build-deadline-c1259.json).

O C1265 autentica o ZIP atual e atualiza uma instalação na VM preparada.
O monitor encerra a VM durante a conferência do componente Direct3D 12
após novos swapouts no Mac. A sonda MFIFO ainda não havia iniciado.
[C1265](evidence/windows-x86-warp-host-memory-c1265.json).

O C955 reconfere os três candidatos e compara suas fontes com a main até
`82ac8a7`. Além da documentação, mudou uma linha de limpeza em um teste
Rust para Unix. O GS registra o hash do arquivo inteiro. O gerador Windows
também inclui esse arquivo no hash de sua adaptação. Os dois hashes mudam
e afetam a identidade de build. O ensaio C955 usou os pacotes de `9160551`.
[Comparação de fontes e recibos](evidence/native-delivery-source-scope-c955.json).

O C960 recompila o ZIP macOS ARM64 de `5e4574b` e confere os 5.388
arquivos do manifesto. A instalação isolada e offline passa no reparo e
em cinco casos de VU1 com ISO sintética. GoW I e II recompilam a partir das
ISOs e completam quatro reaberturas de 1.500 quadros em Metal 1× e 2×,
sem janela e com áudio de teste. Os ciclos e contadores do GS conferem
com o C838. Os três builds registram o hash de fonte previsto pelo C955.
O teste usa um Mac preparado e assinatura ad hoc.
[Pacote e validação C960](evidence/macos-arm64-delivery-package-c960.json).
No C1000, a atualização offline de `9160551` para o mesmo ZIP recusa a
instalação com manifesto misto e preserva sete arquivos de cache e
persistência por SHA-256 e horário de modificação. O perfil sintético
reabre com 47.185.922 ciclos antes e depois. A CLI atual passa os controles
de prazo e atualização incremental em Metal. [C1000](evidence/macos-arm64-aligned-cli-c1000.json).
O C1016 extrai o mesmo ZIP e testa a CLI ordinária offline com uma ISO
sintética. `build`, `verify`, `run`, `refresh-runtime` e `compile-vu`
passam no fluxo sem janela, com GS desligado e áudio de teste. Após a
recompilação incremental, um processo novo verifica os valores esperados
na RAM do EE. Cache, executável e marcador de save preservam hash e mtime
durante a reabertura. A fixture VU foi compilada em uma etapa separada após
a interrupção do smoke do pacote. [C1016](evidence/macos-arm64-ordinary-cli-c1016.json).

O C967 gera o TAR.GZ Linux x86_64 da mesma revisão `5e4574b`.
O Debian amd64 sob Rosetta confere 1.362 arquivos, recupera a CLI em uma
instalação limpa sem rede e atualiza a instalação de `67a9c62` com os
marcadores preservados. Os 29 casos CRT sintéticos repetem as paradas,
registros e estados do C891 em Vulkan/Lavapipe com áudio de teste.
[C967](evidence/linux-x86-aligned-delivery-c967.json).

O C972 extrai esse TAR.GZ em Debian offline e compila GoW I e II das ISOs.
Cada jogo reabre pelo cache em 1× e 2× e completa 600 quadros por execução
sem janela, em Vulkan/Lavapipe com SDL dummy. Os ciclos e os contadores
do GS repetem a referência C839, com os cartões e o inventário preservados.
[C972](evidence/linux-x86-aligned-retail-c972.json).

O C974 gera o ZIP Windows x86_64 de `5e4574b` com MSVC em uma VM offline.
Uma segunda VM limpa abre a CLI sem elevação, confere 1.369 arquivos,
repara o launcher truncado e atualiza a instalação de `274537b`. Os
marcadores de cache e save conservam hash, tamanho e horário. Em uma VM
preparada, o mesmo ZIP compila e executa a fixture VU1 em Direct3D 12/WARP.
A reabertura do cache para no limite de oito quadros em 1×, confere os
1.504 bytes do mailbox e registra zero chamadas VU1 interpretadas. O
ensaio usa áudio dummy.
[C974](evidence/windows-x86-aligned-delivery-c974.json).

No C984, o ZIP compila GoW I e II a partir das ISOs em leitura. Os quatro
boots sem janela completam 300 quadros em 1× e 2× com Direct3D 12/WARP e
SDL dummy. Por jogo, os ciclos e a contagem de qwords do GS coincidem nas
duas escalas. Zero erros do GS e zero chamadas VU1 interpretadas foram
registrados. O recibo após o desligamento confere os estados dos
processos, os cartões e os arquivos de cache. [C984](evidence/windows-x86-aligned-retail-c984.json).

Os três candidatos de `10aa92c` passaram em extração, abertura da CLI,
reparo e atualização de `cf6e5a4`. No Mac preparado, o ZIP passa pelo bootstrap
de dependências, compila GoW I e II a partir das ISOs e gera um cache
novo por jogo. Os quatro boots sem janela pelo cache, em 1× e 2×,
completam 1.500 quadros com zero erros do GS e preservam os
cartões. O mesmo launcher também reabre os caches de `7b1b50f`.
[Recibos dos três pacotes](evidence/native-packages-10aa92c.json) ·
[Compilação das ISOs no Mac](evidence/macos-metal-retail-cold-c761.json) ·
[Retomada dos caches anteriores](evidence/macos-metal-retail-reopen-c760.json).

O TAR.GZ Linux de `10aa92c` prepara as dependências e compila os dois
GoWs a partir das ISOs em Debian amd64 offline via Rosetta. Cada perfil
passa em `verify --native-gs` e reabre pelo cache em 1× e 2×, por 600 quadros
sem janela, com Lavapipe e áudio dummy. [Prova C765](evidence/linux-x86-aligned-retail-c765.json).

Na VM Windows x64 offline, um launcher MSVC recompilado usa os insumos
extraídos do ZIP `10aa92c`. O build registra GoW I a partir da ISO, passa
em `verify --native-gs` e reabre pelo cache em 1× e 2× por 300 quadros
sem janela, com D3D12/WARP e áudio dummy.
[Prova C779](evidence/windows-retail-warm-reopen-c779.json).

O ZIP ARM64 e o TAR.GZ Linux x86_64 de `67a9c62` passam em extração,
reparo e atualização a partir de versões anteriores. A CLI dos pacotes
compila e executa a ISO sintética em Metal e Vulkan/Lavapipe. O launcher
do ZIP ARM64 tem assinatura ad hoc. O TAR.GZ foi testado em Debian amd64
offline via Rosetta. [Mac C785](evidence/macos-arm64-current-cli-c785.json) · [Linux C786](evidence/linux-x86-current-cli-c786.json).

O mesmo ZIP ARM64 de `67a9c62` compila GoW I e GoW II a partir das ISOs
em extração nova no Mac preparado. O bootstrap offline reaproveita as
dependências fixadas. A CLI verifica os dois perfis e reabre cada jogo
pelo cache em 1× e 2×. Os quatro ensaios de 1.500 quadros repetem os
ciclos e contadores do GS do C761, com Metal e áudio dummy. Os cartões
de teste são preservados. [Prova C798](evidence/macos-metal-retail-current-c798.json).

O ZIP ARM64 de `7eff77c` inclui o ajuste CRT do C808. Em extração nova
no Mac preparado, o bootstrap offline prepara as dependências e a CLI
compila a ISO sintética CRT. Em Metal 2×, os 24 modos e cinco controles
repetem os valores de `SMODE1`. O verificador recusa o launcher truncado.
Após reaplicar o ZIP, o perfil reabre pelo cache nos mesmos ciclos, com
cinco arquivos do perfil, cartão e marcador preservados.
[Prova C816](evidence/macos-metal-crt-package-c816.json).
No C817, o mesmo ZIP compila GoW I e II a partir das ISOs em extração
nova no Mac preparado. Os quatro boots headless pelo cache, em 1× e 2×,
completam 1.500 quadros cada. Ciclos, contadores do GS e chamadas VU1
interpretadas repetem o C798. Os dois cartões de teste são preservados.
[Prova C817](evidence/macos-metal-crt-retail-c817.json).

O mesmo TAR.GZ Linux de `67a9c62` compila GoW I e II a partir de ISOs
em uma VM Debian amd64 offline. A CLI verifica os dois perfis e reabre
cada jogo pelo cache em 1× e 2×. Os quatro ensaios de 600 quadros
repetem os ciclos e contadores do GS do C765, com Vulkan/Lavapipe e
áudio dummy. Os cartões de teste são preservados.
[Prova C795](evidence/linux-x86-retail-package-c795.json).

O C820 produz o TAR.GZ Linux x86_64 de `23fe790` com a receita de
`SetGsCrt` em uma VM Debian sob Rosetta. A atualização de `67a9c62`
recusa a instalação mista e preserva os marcadores de save e cache.
Um segundo Debian amd64, limpo, sem disco gravável e sem rede, confere
1.242 arquivos, abre a CLI e repete o reparo do launcher truncado.
[Prova C820](evidence/linux-x86-clean-current-c820.json).
No C821, a CLI extraída desse TAR.GZ compila a ISO sintética CRT. Em
Vulkan/Lavapipe 2×, os 24 modos e cinco controles confirmam `SMODE1`
no estado do guest e no estado do GS. O inventário da instalação
confere após a execução. [Prova C821](evidence/linux-x86-vulkan-crt-c821.json).
No C822, essa instalação compila GoW I e II a partir das ISOs e verifica
os dois perfis. Os quatro boots headless de 600 quadros em 1× e 2×
repetem os ciclos e contadores do C795, com Vulkan/Lavapipe e áudio dummy.
Os cartões de teste e o cache de cada jogo permanecem íntegros.
[Prova C822](evidence/linux-x86-current-retail-c822.json).

O ZIP Windows x86_64 de `67a9c62` é compilado com MSVC e tem 1.212
arquivos verificados. Em uma VM Windows Server 2022 limpa e offline, a
CLI passa na abertura, no reparo do executável truncado e na atualização
de `10aa92c`. O teste recusa uma instalação mista, recupera a anterior
e conserva os marcadores de save e cache. Na VM preparada, a CLI desse
ZIP registra uma ISO sintética e reabre o cache por oito quadros em
Direct3D 12/WARP, com áudio dummy.
[Pacote C784](evidence/windows-x86-current-package-c784.json) · [Execução da ISO](evidence/windows-x86-current-vu-c784.json).

No C801, a CLI do ZIP `67a9c62` compila GoW I a partir da ISO com estado
novo e dependências nativas preparadas. Depois de verificar o perfil,
reabre pelo cache em 1× e 2×. As duas execuções sem janela completam
300 quadros em Direct3D 12/WARP com áudio dummy, zero erros do GS e
cartão de teste preservado. GoW II passa na inspeção. Depois que a CLI
anuncia a recompilação AOT, o monitor encerra a VM ao cruzar o piso de
8 GiB livres no Mac. O build de GoW II, a CI final e o aceite físico
seguem em validação.
[Prova C801](evidence/windows-retail-zip-c801.json).

O C826 produz o ZIP Windows x86_64 de `274537b` com MSVC e a rede
desligada. Em Windows Server 2022 limpo, a CLI abre sem elevação ou
redistribuível MSVC. Os 1.255 arquivos passam no inventário após reparar
o executável truncado. A atualização de `67a9c62` recusa a instalação
mista, restaura o antecessor e aplica o novo ZIP, com os marcadores de
save e cache preservados. [Prova C826](evidence/windows-x86-clean-package-c826.json).

No C834, a CLI desse ZIP compila e verifica a fixture VU1 em uma VM
preparada com as dependências e a árvore de fontes GS verificada. O
perfil reabre pelo cache em Direct3D 12/WARP com áudio dummy. Chega ao
limite de oito quadros e reproduz os 1.504 bytes da referência com zero
chamadas VU1 interpretadas. O GS registra zero qwords e primitivas.
[Prova C834](evidence/windows-x86-prepared-warp-c834.json).

O C837 recompila o módulo de extração de `7c5a694` em MSVC. A preparação
a frio valida a árvore de 2.934 arquivos do archive incluído no C826 e
retira a pasta temporária da tentativa. A prova usa o exemplo de preparo
com a correção. A CLI distribuída ainda precisa incorporar essa revisão.
[C837](evidence/windows-gs-source-extraction-c837.json).

O C829 usa o mesmo ZIP para recompilar GoW I e II de ISOs somente leitura.
GoW I completa 300 quadros em 1×. GoW II completa 300 quadros em 1× e 2×,
com os mesmos ciclos e cartão preservado. Os três boots usam WARP e áudio
dummy, com zero erros do GS e zero chamadas VU1 interpretadas. A sonda de
processos da VM expira antes de iniciar GoW I em 2×.
[C829](evidence/windows-x86-aligned-retail-c829.json).

O C852 reabre GoW I em 2× pelo mesmo cache do ZIP Windows. O runner
completa 300 quadros com os mesmos ciclos e qwords do GS de 1×.
O recibo no disco da VM confirma o encerramento da CLI apesar do
código ausente na leitura do supervisor PowerShell. [C852](evidence/windows-x86-aligned-gow1-scale-c852.json).

O C830 gera o ZIP Metal ARM64 de `274537b`, a mesma revisão do ZIP
Windows C826. O launcher recompilado tem os mesmos bytes do C816. A
extração nova no Mac preparado confere 5.274 arquivos e compila uma ISO
sintética com as dependências fixadas e a rede bloqueada. A execução AOT
reproduz os 1.504 bytes de referência da VU1 com o GS/Metal ativo. O reparo
conserva os ciclos da abertura pelo cache, cinco arquivos AOT, um marcador
de teste e o cartão.
[Prova C830](evidence/macos-metal-aligned-package-c830.json).

O C851 verifica seleção de projeto, limites de descoberta, quadros e
escala no mesmo ZIP. A repetição da matriz com o observador habilitado
confirma o encerramento do processo nativo no timeout de 3 s.
[C851](evidence/macos-metal-aligned-cli-c851.json).

No C838, a CLI desse mesmo ZIP compila GoW I e II a partir das ISOs em
uma extração nova e offline. Os quatro boots pelo cache em 1× e 2×
completam 1.500 quadros cada com Metal e áudio dummy. Repetem os ciclos e
contadores do C817, com zero erros do GS e zero chamadas VU1 interpretadas.
Os dois cartões de teste e os arquivos do cache preservam hashes e datas
de modificação. [Prova C838](evidence/macos-metal-aligned-retail-c838.json).

O C841 atualiza a instalação preparada de `67a9c62` com o ZIP C830.
O verificador recusa o manifesto misto. Após aplicar a atualização, o
perfil sintético reabre em Metal nos mesmos 47.185.922 ciclos. Os cinco
arquivos AOT, o cartão de teste e o marcador preservam hashes e datas de
modificação. [Prova C841](evidence/macos-metal-aligned-upgrade-c841.json).

O C831 gera o TAR.GZ Linux x86_64 de `274537b`, a mesma revisão dos
ZIPs locais. O ELF recompilado tem os mesmos bytes do C820. A atualização
de `67a9c62` recusa a instalação mista e preserva os marcadores de save e
cache. Um segundo Debian amd64, limpo e sem disco persistente, confere
1.248 arquivos e reabre a CLI após reparar o executável truncado. As duas
VMs executam sob Rosetta com a rede bloqueada.
[Prova C831](evidence/linux-x86-aligned-package-c831.json).

No C839, a CLI do TAR.GZ C831 passa pelos 29 casos CRT e compila GoW I e
II a partir das ISOs em Debian amd64 offline. Os quatro boots pelo cache
em 1× e 2× chegam ao limite de 600 quadros, com Vulkan/Lavapipe e áudio
dummy. Os ciclos e contadores do GS repetem os do C822, e o inventário,
os cartões de teste e o cache de cada jogo conferem após a execução.
[Prova C839](evidence/linux-x86-aligned-retail-c839.json).

O C849 reabre os dois perfis do C839 em janelas X11 e confirma PCM
estéreo na saída ALSA virtual. Os dois boots chegam ao limite de 900
quadros, encerram a janela e preservam perfis e cartões. A fila de áudio
do runtime registra 160 e 165 ocorrências de underrun sob carga da VM.
[Prova C849](evidence/linux-x86-aligned-window-alsa-c849.json).

Os três pacotes da CI de `9fcb76b` têm inventário conferido após download.
A CI executa uma ISO sintética em Vulkan/Lavapipe no Linux e D3D12/WARP
no Windows. A primeira abertura e o reparo passam em VMs limpas e
offline com Debian amd64 e Windows Server 2022 x64. Cada VM preserva seus
marcadores sintéticos de save e cache. O dispositivo de áudio virtual
do Windows reproduz um tom de controle. A atualização dos dois pacotes
de `7d01324` para `9fcb76b` passou na CI. [Recibos dos pacotes e VMs](evidence/m7-x86-clean-vms-9fcb76b.json).

O ZIP Metal local de `7b1b50f` tem 5.168 arquivos e passa em extração
APFS nova no Mac preparado. A ISO sintética cobre build, retomada,
atualização incremental com cancelamento e reparo do executável parcial.
Na atualização de `9fcb76b` para `7b1b50f`, o ZIP recusa a instalação
mista e retoma o cache sintético com os mesmos ciclos, hashes e horários de
modificação dos sete arquivos protegidos. O runner GS/Metal compilado pelo
ZIP reproduz os 1.504 bytes dos cinco casos de MAC e STATUS da VU1 com AOT.
GoW I e GoW II compilam a partir das ISOs e reabrem pelo cache em 1× e 2×.
Cada execução sem janela completa 1.500 quadros, com zero erros do GS e
zero chamadas interpretadas de VU1. Os cartões de teste são preservados.
Os 11 binários Mach-O passam na verificação estrita de assinatura.
O pacote usa assinatura ad hoc. O teste acompanhado de GoW II a 2×
usou o ZIP `9fcb76b`. Instalação em Mac limpo e confiança Apple seguem
abertas. [Provas do ZIP Metal](evidence/macos-metal-vu-package-c704.json) ·
[Sessão acompanhada](evidence/macos-metal-9fcb76b-attended.json).

O ZIP Metal de `cf6e5a4` passa na extração APFS, na abertura da CLI e no
reparo do executável por reaplicação do arquivo. A verificação cobre 5.171
arquivos, e o reparo preserva o save e o cache sintéticos. As 13 mudanças
no inventário em relação ao ZIP de `7b1b50f` ficam na documentação. O
launcher ARM64 assinado e os insumos fixados do Metal têm os mesmos hashes.
[Recibo C708](evidence/macos-metal-matched-revision-c708.json).

O TAR.GZ Vulkan local de `ba454f3` tem 1.143 arquivos verificados. O
reparo do executável preserva os bytes e o horário de modificação do
marcador sintético de save. Em uma extração nova no Debian amd64 via
Rosetta, a ISO sintética passa em build, retomada, opções de CLI e janela
X11 virtual, com Lavapipe e áudio de teste. O runner reproduz os mesmos
1.504 bytes dos cinco casos da VU1. A execução dos GoWs neste pacote e a
validação com GPU e áudio físicos seguem abertas.
[Provas do TAR.GZ Vulkan](evidence/linux-x86-vu-package-c705.json).

O TAR.GZ Vulkan de `cf6e5a4` passa na extração, na abertura da CLI e no
reparo do executável em Debian amd64 offline. A verificação cobre 1.145
arquivos, e o reparo preserva o marcador sintético de save. As 12
mudanças no inventário em relação a `ba454f3` ficam na documentação. O
launcher ELF e os insumos fixados do Vulkan têm os mesmos hashes.
[Recibo C709](evidence/linux-vulkan-matched-revision-c709.json).

O ZIP Windows x86_64 de `cf6e5a4` foi compilado com MSVC em Windows
Server 2022 offline. A verificação cobre 1.152 arquivos e o launcher
PE32+ AMD64. Uma VM Windows limpa, sem ferramentas de build ou
redistribuível MSVC, confirmou a abertura da CLI e o reparo com dois
marcadores sintéticos de save e cache preservados. Um ensaio separado
confirmou um tom de 750 Hz na saída virtual. A execução de jogos
com este ZIP e o aceite em hardware físico seguem em validação.
[Recibo C707](evidence/windows-d3d12-matched-revision-c707.json).

Cada pacote entrega o framework. O usuário aponta sua ISO; a preparação
identifica formato/edição, informa a cobertura conhecida e constrói EE/VU AOT
com o runtime/GS do alvo. A ISO continua acessível para os dados do jogo.
A primeira preparação exige compilador C++ e dependências; aberturas
seguintes reutilizam o build, com saves persistentes separados.

A interface atual é CLI. Seleção gráfica da ISO e preparação automática das
dependências são trabalho de produto ainda a entregar. O fluxo genérico usa
perfis automáticos para títulos sem cadastro; os perfis conhecidos acrescentam
metadados/opções. A [M8](master-plan.md#m8--generalização) aplica esse
mesmo fluxo a um terceiro jogo comercial.
A existência da CLI em um alvo não qualifica o jogo, o GS ou seu pacote.

## Requisitos de CPU, GPU e sistema

| Alvo | Requisitos dos candidatos GS | Ambiente já testado |
|---|---|---|
| macOS | Apple Silicon (ARM64) com Metal. As dylibs do pacote GS/Metal exigem macOS 27.0 ou posterior. | Apple M4 com 24 GB de memória unificada, macOS 27.2.1. [Pacote Metal](evidence/macos-metal-c4ed8b1-candidate.json) · [Piso das dylibs](evidence/macos-metal-pinned-inputs.json) |
| Linux | CPU x86-64 com SSE4.1, glibc 2.34 ou posterior para a CLI. GPU e driver com Vulkan 1.1 e suporte a swapchain para janela. | Debian 12 x86-64 na CI. Na VM ARM64, o ambiente Debian x86-64 rodou via Rosetta. Ambos usaram Vulkan/Lavapipe. [GoW I/II na VM](evidence/linux-x86-retail-local-vm.json) |
| Windows | CPU x86-64 com SSE4.1. GPU e driver com Direct3D 12, feature level 11_0 (12_0 nas GPUs Intel no build de release). | Windows Server 2022 x64 em CI e em VM, com D3D12/WARP. [GoW I](evidence/windows-x86-gow1-local-vm.json) · [GoW II](evidence/windows-x86-gow2-local-vm.json) |

A primeira compilação a partir da ISO usa ferramentas nativas C/C++ do alvo
e grava os binários do jogo em cache. O [guia de build](development.md#identificação-e-build-genéricos)
lista as ferramentas. As aberturas seguintes reutilizam o cache.

### Configuração de referência para Windows e Linux

- Para validar 1× e 2× após compilar o jogo, comece com **8 GB de RAM**, um
  **Core i5-10400** e uma **GeForce GTX 1650 de 4 GB**. Use Direct3D 12 no
  Windows e Vulkan no Linux, com o driver NVIDIA. Essa configuração é o
  ponto de partida da validação. O mínimo de RAM e a taxa de quadros ainda
  precisam ser medidos em um PC físico. [CPU Intel](https://www.intel.com/content/www/us/en/products/sku/199271/intel-core-i510400-processor-12m-cache-up-to-4-30-ghz/specifications.html) · [GPUs GeForce](https://www.nvidia.com/en-au/geforce/graphics-cards/compare/) · [Driver Vulkan](https://developer.nvidia.com/vulkan-driver)
- Para medir escala interna 4× e saída 4K (3840 × 2160), use uma
  **GeForce RTX 5060 de 8 GB** como referência. Meça as duas opções
  separadamente e registre FPS e tempo por quadro em cada jogo.
  [Especificações NVIDIA](https://www.nvidia.com/en-us/geforce/graphics-cards/50-series/rtx-5060-family/)

Em GoW II a 2×, durante o gameplay em Rhodes, o `vmmap` reportou cerca de
441 MiB de footprint físico para o processo do jogo no Mac, com pico de
661 MiB. Em uma VM Linux com 4 GiB, a CLI de `f96a410` reabriu
GoW I e II em 1×/2× a partir do cache, com Lavapipe e áudio de teste.
A primeira compilação a partir da ISO, o consumo total do sistema e o
desempenho em GPU física ainda exigem medições próprias.
[Medições e escopo](evidence/host-memory-observations.json)

## Temporários da validação local em VM

No Mac, reserve o diretório de trabalho antes de gerar os discos da VM.
Use o caminho retornado para o overlay gravável, a mídia temporária e a
saída bruta. A repetição do mesmo comando reutiliza o diretório e confere
o orçamento restante. Mantenha o disco-base, as ISOs e os saves persistentes
nos seus caminhos de origem.

```sh
case_dir=.work/m7-closeout/local-windows-current
mkdir -p "$case_dir"
scratch=$(python3 -B scripts/validation_scratch.py reserve "$case_dir/scratch.json" \
  --budget-mib 12288 --reserve-mib 18432)
```

Ao coletar o resultado, grave o ZIP de prova no diretório do caso. Depois
que a VM encerrar, `retire` confere o ZIP e os arquivos abertos, move o
diretório para a Lixeira no mesmo volume e registra os bytes movidos.
Retome o caso somente depois do recibo.

```sh
python3 -B scripts/validation_scratch.py retire "$case_dir/scratch.json" "$case_dir/proof.zip"
```

### Recriar as VMs de validação

- **Windows x86_64.** Use a mídia de avaliação do Windows Server 2022
  Standard (build 20348) e o QEMU x86_64 do UTM 5.0.8. A receita C826
  verifica as mídias pelo SHA-256, instala offline sobre um disco virtual
  de 40 GiB e cria camadas descartáveis para o build e o consumo. Os
  replays registrados usam quatro vCPUs e 6 GiB de RAM.
  Use a CLI sem elevação no guest limpo. Para repetir a recompilação dos
  jogos, prepare MSVC e os arquivos fixados no guest de build e use o
  replay C829 com as ISOs e os cartões de teste em suas origens.
  [Build e guest limpo](evidence/windows-x86-clean-package-c826.json) ·
  [Recompilação dos GoWs](evidence/windows-x86-aligned-retail-c829.json).
- **Linux x86_64.** Use um ambiente Debian amd64 via Rosetta no guest
  Linux ARM64. A receita C831 aponta para `workbench.py prepare` para recriar o
  ambiente a partir dos insumos fixados. O TAR.GZ do candidato abre e
  repara em um segundo guest limpo. Para observar janela e áudio de teste,
  use X11, Lavapipe e a saída ALSA virtual do C849.
  [Receita Debian](evidence/linux-x86-aligned-package-c831.json) ·
  [Janela e ALSA virtual](evidence/linux-x86-aligned-window-alsa-c849.json).

Guarde os pacotes, recibos, ISOs de origem e saves. Retire para a Lixeira
as camadas recriáveis após o encerramento da VM e a verificação da prova.

## Contrato comum dos candidatos

`scripts/check.sh` executa o mesmo validador de fontes usado pelos
empacotadores: referências locais, identidades sintéticas, pins de CI e
exclusão de dados privados são conferidos antes do build. Relatórios
versionados usam caminhos relativos; logs e artefatos reais ficam privados.
[Escopo e regressão](evidence/package-source-validation.json).

O C578 verifica os bytes e os avisos de licença dos três candidatos após
extração em diretórios temporários no Mac. O verificador de instalação
aceita o marcador persistente, recusa um aviso truncado e volta a aprovar
a instalação depois de restaurá-lo. A validação em máquinas de usuário
continua pendente. [Inventários dos candidatos](evidence/native-package-inventory-c578.json).

`python3 scripts/package_framework.py` constrói o candidato do host atual;
não faz cross-compilation. Cargo recebe o target explícito e o empacotador
seleciona o executável desse mesmo diretório. O núcleo `package_common.py`
compartilha cópia do payload publicável, notices resolvidos para o target,
SHA-256 e verificação. `package_macos.py` preserva schema1 e assinatura ad hoc.
O build da CLI remapeia o caminho do checkout nos diagnósticos Rust. O
empacotador confere os bytes do executável recém-produzido antes de arquivar.

Linux gera TAR.GZ e wrapper shell; Windows gera ZIP e usa
`bin/ps2-reloaded.exe --project .` a partir da instalação extraída. Schema2
vincula ELF64/PE32+ x86_64 ao backend do alvo. O inventário Linux confere modos
POSIX; Windows confere o atributo somente leitura, sem certificar ACLs.
`readelf` registra bibliotecas/interpreter/versões ABI no Linux;
`llvm-readobj` registra os imports PE no Windows. Esses relatórios não
certificam o fechamento de bibliotecas em uma máquina limpa.

O produtor Windows pede vínculo estático do runtime C do MSVC na CLI e
confere os imports PE. O ZIP de `ea78738` passa em `--version` e `--help`
em uma VM Windows Server 2022 x64 offline, sem instalar o redistribuível.
[Primeira abertura Windows](evidence/windows-clean-launch-2022.json) ·
[Artefatos dos três alvos](evidence/native-packages-ea78738.json).

Na VM preparada e offline, a CLI do ZIP `f96a410` registra GoW I e II a
partir das ISOs e verifica os perfis. Cada jogo reabre pelo cache e para
no limite de 300 quadros em 1× e 2×, sem janela, com D3D12/WARP e áudio
dummy.
[GoW I](evidence/windows-x86-package-f96a410-retail-gow1-vm.json) ·
[GoW II](evidence/windows-x86-package-f96a410-retail-gow2-vm.json).

Um teste separado usa o mesmo cache de GoW I no modo janela padrão da CLI.
O log confirma Win32, 120 quadros em 1×, D3D12/WARP e áudio dummy.
[Teste Win32](evidence/windows-x86-package-f96a410-retail-gow1-win32.json).

GoW II chega ao menu em Win32 com o cache de `f96a410` e para normalmente
aos 600 quadros em 1×. Na VM Windows offline, o runner abre WASAPI a 48 kHz
em um dispositivo virtual. O WAV do QEMU contém sinal no intervalo de
foco observado, e a fila de áudio registra 138 faltas.
[Janela e áudio virtual](evidence/windows-x86-package-f96a410-retail-gow2-wasapi-completion.json).

Na VM Linux offline, a verificação do TAR.GZ `f96a410` confere 960 arquivos
extraídos. A CLI verifica e reabre os caches dos dois GoWs no modo janela
padrão. Em 1× com Vulkan/Lavapipe, cada jogo completa 900 quadros e
apresenta imagem em uma janela X11
de 960×720. A saída ALSA entrega PCM a um consumidor virtual ritmado a
48 kHz. A fila registra 156 faltas em GoW I e 155 em GoW II nessa bancada.
[Imagem, áudio e reprodução](evidence/linux-x86-package-f96a410-retail-window.json).

Antes da preparação, confira o extraído:

```sh
python3 scripts/package_framework.py --verify .
python3 scripts/fetch_upstreams.py --sources-only
python3 scripts/package_framework.py --verify-installed .
```

No Windows, use o Python instalado. `--sources-only` obtém os três checkouts
abertos fixados; não prepara compiladores, SDL ou dependências GS. O primeiro
build continua exigindo as ferramentas e dependências nativas documentadas.
O candidato básico continua disponível. Em Linux e Windows, o produtor pode
gerar o pacote GS nativo com `package_framework.py --gs-source-archive PCSX2_ARCHIVE
--dependency-archives DIRETORIO`. O inventário vincula os arquivos entregues
aos pins e à revisão dos shaders. A verificação instalada recusa sobras na
pasta de fontes GS quando o pacote ou seu inventário muda. Para confirmar a
autenticidade do pacote, use o SHA-256 obtido do canal de distribuição.
O pacote Metal mantém seu
[fluxo próprio](#entradas-gsmetal-no-pacote).

Use o valor de `build.game_id` retornado por `build-gs` no lugar de
`GAME_ID` para verificar o perfil e abrir o jogo em uma janela a 2×.
No Linux, execute na pasta extraída, com as ferramentas nativas instaladas.
Nos pacotes com a seleção anterior, `build ISO` exige a biblioteca estática
wgpu-native. O bootstrap Linux prepara os insumos do fluxo `build-gs` abaixo.
O [candidato com GS nativo como padrão](#candidato-com-gs-nativo-como-padrão)
usa esses insumos em `build ISO`. [C1032](evidence/linux-x86-cli-routes-c1032.json).

```sh
python3 scripts/package_framework.py --verify .
./scripts/bootstrap.sh --dependencies-only
./ps2-reloaded build-gs auto share/gs-source/pcsx2-source.tar.gz --iso /caminho/jogo.iso
./ps2-reloaded verify GAME_ID --native-gs
./ps2-reloaded run GAME_ID --native-gs --scale 2
```

No Windows, execute na pasta extraída em um PowerShell com o ambiente
MSVC x64. O build usa `clang-cl`, CMake, Ninja, Python e Git for Windows com Bash.
O launcher usa o `tar.exe` do diretório de sistema do Windows para extrair
os arquivos fixados do GS e de suas dependências, incluindo ZIPs.

```powershell
python scripts/package_framework.py --verify .
python scripts/fetch_upstreams.py --sources-only
.\bin\ps2-reloaded.exe --project . prepare-runtime-sources
python scripts/package_framework.py --verify-installed .
.\bin\ps2-reloaded.exe --project . build-gs auto share/gs-source/pcsx2-source.tar.gz --iso C:\Jogos\jogo.iso --dependency-archives share/gs-source/dependencies
.\bin\ps2-reloaded.exe --project . verify GAME_ID --native-gs
.\bin\ps2-reloaded.exe --project . run GAME_ID --native-gs --scale 2
```

A CI gera e extrai o candidato fora do checkout, em caminho com espaço e
Unicode, verifica o inventário e executa a CLI extraída. A prova cobre help,
versão, inspeção de ISO própria, preparo público das fontes e doctor,
recusa de adulteração/arquivos extras e preservação de um marcador de card.
A geração e o consumo básico da CLI passaram nos três hosts. No Linux,
o gate com ISO própria também passou: dependências novas dentro do pacote,
CLI preservada sem build Rust, AOT EE/VU, Vulkan em 1×/2×, X11 virtual e
retomada integral. Cinco arquivos em cache conservaram SHA/mtime; seis
estados GS e os ciclos medidos coincidiram com o controle do checkout.
Esse perfil usa ferramentas de desenvolvimento instaladas, Lavapipe e áudio
dummy. No Mac, o pacote GS/Metal também percorre ISO de GoW I→AOT→execução,
VU incremental, refresh e cache, com o checkout negado aos processos do
consumidor. SDL/recompiladores são preparados na instalação externa; CMake e
Ninja reutilizam cópias das versões instaladas, sem build Rust. Estado inteiro,
PCM, ciclos e imagens de duas sequências conferem com a referência retida.
Card/marcador persistem nas atualizações e aberturas 1×/2×; ZIP/recibo e cópia
recebida são verificados. [Prova e limites Mac](evidence/macos-native-consumer.json).
Jogos comerciais no Linux e Windows, instalação em máquina limpa e
hardware físico mantêm critérios próprios.
[Artefatos, revisões e limites](evidence/framework-packages.json).

O gate Windows recebe `--source-archive` e `--dependency-archives` para
produzir o ZIP. A extração fornece o GS, os arquivos GS/SDL fixados, a CLI e
os scripts ao consumidor. `--windows-proof-driver`, `--vcvars` e o supervisor
Job continuam sendo instrumentos de CI. O build público prepara
GS/SDL/recompiladores com o MSVC x64 instalado. Os dois mixers
percorrem o mesmo fluxo, com Win32/áudio dummy e WARP. O checkout novo das
dependências conserva bytes LF por opções Git locais ao comando; configuração
global e checkouts existentes permanecem intactos. Para ferramentas Windows,
Rust usa aliases curtos nativos dos diretórios quando o volume os fornece;
o nome do executável e os arquivos de origem permanecem os mesmos. Saídas
ainda ausentes conservam o nome e usam o diretório existente correspondente.
Isso não ativa nomes 8.3 no volume nem elimina os limites de ferramentas sem
suporte a caminhos longos: sem aliases, pode ser necessário um caminho de
instalação mais curto. O perfil de CI usa disco local; caminhos UNC e
instalação limpa mantêm aceite próprio.

A extração de fontes GS/SDL no Windows usa `sources/<16 hex>/src`. O lock
de preparação protege o SHA-256 completo do archive, que é conferido antes
de extrair. A árvore extraída passa pela mesma verificação integral ao
reabrir. O caminho do header FreeType mais longo no log de `2a10dd4` tem 265
unidades UTF-16 e fica com 205 nesse layout no mesmo diretório de instalação.
[Falha e controle de caminho](evidence/windows-dependency-source-paths.json).

O ZIP Windows de `3983c6a` passou dessa etapa e parou no SDL. O Ninja
voltou a registrar `path too long` ao compilar dois objetos Direct3D no
modo `/showIncludes`. A configuração comum do Windows passa a fazer o
`clang-cl` gravar as dependências em arquivo, seguindo o CMake upstream.
O controle local compilou objetos COFF de C e C++, registrou no Ninja um
header com caminho de 327 bytes e recompilou os dois ao alterá-lo.
[Evidência](evidence/windows-clang-depfiles.json) ·
[Regra upstream do CMake](https://github.com/Kitware/CMake/commit/ed0f48e79bd7cffe1fcc18cc6b8539219f14f6d6).

O ZIP de `909d48d` passou do SDL. O `lib.exe` falhou ao abrir um
objeto da biblioteca estática do GS. O caminho absoluto reconstruído tem
261 unidades UTF-16, contando o diretório `build` do CMake. O componente
Windows passa a usar `.work/gs/<slot>/build`, que deixa o mesmo caminho com
246 unidades no diretório do ensaio. O slot segue vinculado ao SHA-256
completo e bloqueado durante a compilação. A CI de `552ad17` passou pela
biblioteca do GS.
[Evidência da CI](evidence/windows-gs-component-path.json) ·
[Limite de caminhos Win32](https://learn.microsoft.com/en-us/windows/win32/fileio/maximum-file-path-limitation).

O primeiro build AOT pelo ZIP de `552ad17` avançou até o teste do
compilador em CMake, onde `rc.exe` retornou `RC1109` ao gravar
`manifest.res`. O estágio Windows agora usa `.work/win-aot/<slot>` com
16 dígitos do SHA-256 no nome e a identidade inteira registrada dentro
do diretório. A criação exclusiva recusa colisão antes de tocar no
estágio existente. No caminho do log, a saída cai de 267 para 219
unidades UTF-16. A CI de `8fa50bb` passou pelo estágio e qualificou o ZIP.
[Evidência do estágio AOT](evidence/windows-aot-stage-path.json).

O ZIP Windows de `c4ed8b1` passou em Direct3D 12/WARP com ISO própria e os
mixers `web-recomp` e `pcsx2`. A CLI extraída passou as opções de projeto,
escala, quadros e prazo. Com `pcsx2`, `compile-vu` e `refresh-runtime`
preservaram RAM e ciclos e reduziram VU1 interpretada de 1 para 0. O
teste encerrou a árvore após cancelar a recompilação. O par recebido
passou em SHA-256, recibo, PE32+ AMD64 e inventário de 942 arquivos.
[Pacote Windows verificado](evidence/windows-x86-package-c4ed8b1.json).

O gate Linux de consumo nativo usa `scripts/package_smoke.py --work DIRETORIO_NOVO
--source-archive PCSX2_ARCHIVE --dependency-archives DIRETORIO`. O produtor
recebe `shaderc-source.tar.gz` nesse diretório. A extração fornece os dois
arquivos fixados. `bootstrap.sh --dependencies-only` verifica e prepara o
Shaderc do pacote e prepara as demais dependências abertas fixadas.
A ISO própria sem perfil percorre descoberta EE/VU, AOT, registro, execução
em 1×/2× e X11 virtual. Runner, ELF, origem, receipt e archive AOT devem manter
SHA/mtime nas reaberturas. Snapshots usam o runner registrado e seus recursos;
não demonstram save de progresso, campanha ou áudio/GPU físicos. O inventário
imutável e o marcador persistente são conferidos ao final. O resultado real
desse gate é registrado separadamente da geração básica do pacote.

Na CI Linux, checkout e pacote extraído usam jobs independentes com os
mesmos pins e 40 minutos para cada um. O job do pacote prepara os insumos
no próprio consumidor e registra início, limite e duração das etapas.
O código de saída vem do supervisor quando disponível. Em `c4ed8b1`, o job
do pacote passou em 26 min 47 s com Lavapipe, X11 virtual e áudio dummy.
`compile-vu` e `refresh-runtime` conservaram RAM e ciclos e levaram as
chamadas VU1 interpretadas de 1 para 0. O par recebido passou em SHA-256,
recibo e inventário de 935 arquivos.
[Orçamento da CI Linux](evidence/linux-package-ci-budget.json) ·
[Pacote Linux verificado](evidence/linux-x86-package-c4ed8b1.json).

A CI usa VMs x86_64 descartáveis. O job Linux instala as dependências e o
Rust no contêiner Debian executado na VM Ubuntu. O job Windows usa o
MSVC, LLVM e as ferramentas presentes na imagem Windows Server 2022.
Cada job parte de uma extração nova e gera o runner da ISO sintética.
Linux usa Vulkan/Lavapipe e X11 virtual. Windows usa Direct3D 12/WARP
e Win32. Ambos usam áudio dummy.
O aceite cobre esses ambientes. Instalação em máquinas de usuário, jogos
comerciais e GPU/áudio físicos mantêm provas próprias.
[Runners hospedados do GitHub](https://docs.github.com/en/actions/concepts/runners/github-hosted-runners).

O TAR.GZ `c4ed8b1` passou com GoW I e II em uma VM local no M4. O kernel
Linux é ARM64 e o Debian x86_64 roda com tradução de CPU. Depois do
preparo, a VM sem rede recompilou os dois jogos a partir das ISOs comerciais
em leitura. A CLI abriu cada jogo pelo cache em 1× e 2× com Vulkan/Lavapipe,
sem janela e com áudio dummy.
[Prova local](evidence/linux-x86-retail-local-vm.json).

O teste de recuperação usa o mesmo archive de uma instalação já preparada.
O executável recebe uma cópia curta e o verificador da extração íntegra
confirma a recusa. A reaplicação no diretório pai repõe o pacote gerenciado.
Antes e depois, a CLI verifica e abre o mesmo runner por oito quadros. O
cartão montado, um marcador persistente e os cinco arquivos do cache AOT
mantêm SHA-256 e mtime.

Para reaplicar o mesmo pacote, encerre os processos do jogo, confira o
archive pelo SHA-256 de distribuição e verifique uma extração separada.
Use a pasta de instalação com o mesmo nome da raiz dentro do archive.
Extraia sobre o diretório pai da instalação com `tar -xzf ARCHIVE -C PAI
--no-same-owner` no Linux ou `python -m zipfile -e ARCHIVE PAI` no Windows.
Confira a instalação com `package_framework.py --verify-installed` a partir
da extração íntegra. O procedimento passou no Mac preparado e na CI do
TAR.GZ Linux em `3983c6a`. No ZIP Windows de `c4ed8b1`, a prova reabriu os
dois mixers em WARP e preservou 13 arquivos dos perfis, cartões e marcador.
[Recuperação no C422](evidence/native-installation-recovery.json) ·
[Recuperação Linux em CI](evidence/linux-x86-package-3983c6a.json) ·
[Recuperação Windows em CI](evidence/windows-x86-package-c4ed8b1.json).

Para qualificar a migração entre revisões, prepare uma instalação
descartável da revisão antiga com uma ISO própria, um cartão existente e
um perfil nativo já registrado. Use os dois pares de entrega, com archive
e recibo, na mesma plataforma:

```sh
python3 scripts/package_recovery_smoke.py --previous PAR_ANTIGO --candidate PAR_NOVO \
  --project INSTALACAO_DE_TESTE --receipt BUILD_GS_JSON --marker MARCADOR \
  --work DIRETORIO_NOVO
```

No Windows, forneça também `--supervisor` com o exemplo
`supervised_command.exe` construído para x86_64. O teste confirma as
revisões dos pares, recusa colisão de um novo arquivo gerenciado com
conteúdo existente e verifica que um manifesto misto é recusado.
Ele aplica as mudanças de inventário, reabre o runner anterior e compara
ciclos, cartão, marcador e cache AOT. Mantenha o perfil e o marcador dentro
da instalação descartável, o marcador fora do diretório de estado do jogo
e os logs fora dos pares de entrega.
Em ARM64, `a39a28c` → `7746dc8` acrescentou 13 arquivos gerenciados e
trocou 16. Antes e depois, o mesmo runner Metal parou em oito quadros com
os mesmos ciclos. Os controles portáveis exercitam colisão e retirada de
arquivos em Linux TAR.GZ e Windows ZIP.
[Migração C424](evidence/native-package-upgrade.json).

Para preparar o perfil descartável da revisão anterior a partir do próprio
pacote, use `scripts/package_smoke.py --upgrade PAR_ANTIGO PAR_NOVO
--work DIRETORIO_NOVO`. A CLI que veio no pacote anterior constrói a ISO
própria. A prova usa o mesmo runner e cartão antes e depois de aplicar o
segundo pacote. No Windows, passe também `--vcvars`,
`--windows-proof-driver` e `--supervisor` do perfil x64.
O workflow `ci` oferece a mesma prova por disparo manual em
`linux-x86_64` ou `windows-x86_64`, conforme `upgrade_platform`.
Preencha `upgrade` com duas referências `RUN/ARTEFATO/SHA256_DO_ARCHIVE`
separadas por espaço, começando pelo pacote anterior. O job Windows prepara
o supervisor e exercita os dois mixers em D3D12/WARP.

O TAR.GZ Linux de `552ad17` migra para `c4ed8b1` numa VM x86_64 com
Vulkan/Lavapipe. O teste recusa um manifesto misto e confirma oito
quadros e 40.402.403 ciclos ao reabrir o runner em cache em 1× sem janela.
Sete itens conservam SHA-256 e mtime, incluindo cartão e cache.
[Migração Linux](evidence/linux-x86-package-upgrade-c4ed8b1.json).

O ZIP Windows de `8fa50bb` migra para `c4ed8b1` numa VM x86_64 com
Direct3D 12/WARP. O teste recusa o manifesto misto e reabre os dois mixers
em 1× sem janela, com oito quadros e 40.402.403 ciclos por execução.
Treze itens conservam SHA-256 e mtime, incluindo os dois cartões, os
dois caches e o marcador. As quatro execuções confirmam o mesmo adaptador
WARP da preparação. [Migração Windows](evidence/windows-x86-package-upgrade-c4ed8b1.json).

As migrações nas VMs usam ISO própria e áudio dummy. Instalação em máquina
de usuário, execução dos GoWs e validação de GPU e áudio físicos têm
aceite próprio. [Critérios de entrega](#critérios-de-entrega).

### Candidato com GS nativo como padrão

Acrescente `--default-native-gs` ao comando de empacotamento com os insumos
fixados do GS. No Mac, use `scripts/package_macos.py` com
`--gs-source-archive` ou `--gs-input-package`. Em Linux e Windows, use
`scripts/package_framework.py` com `--gs-source-archive` e
`--dependency-archives`.

O ensaio `scripts/package_smoke.py --default-native-gs` testa a atualização
incremental e o reparo pelo fluxo padrão da CLI. No Mac, passe `--gs-input-package`
com os insumos Metal de um pacote extraído e verificado. Na CI Linux e
Windows, selecione `native_default` numa execução manual. O recibo identifica
o perfil escolhido. A execução do candidato final na CI segue pendente.

Depois da preparação do pacote, `build ISO` descobre o jogo e usa o GS do
sistema-alvo com os insumos incluídos. `verify GAME`, `run GAME`,
`compile-vu GAME RECORDINGS` e `refresh-runtime GAME` usam o mesmo perfil
nativo. O identificador do jogo aparece em `build.game_id`. O comando
`doctor` mostra o perfil selecionado. No Mac, o bootstrap desse candidato
prepara as fontes sem baixar wgpu-native.

`--legacy-gs` seleciona o perfil Web Recomp anterior. Para recompilá-lo no
Mac, prepare também a biblioteca fixada com `python3 scripts/fetch_upstreams.py`.
O perfil legado conserva o próprio recibo e continua usando o cartão por
identidade de ELF. Um artefato importado do Web Recomp pode ser reaberto.
Para atualizá-lo, use `--legacy-gs` na atualização e importe de novo com
`build-gs`, ou faça o build direto da ISO no candidato. Pacotes gerados sem
`--default-native-gs` e checkouts mantêm a seleção anterior. A adoção de
release depende dos aceites de M6 e M7.

O ZIP ARM64 `677d06f` passou na extração, no bootstrap offline e no
reparo com assinatura local ad hoc. Em uma ISO sintética, `build`,
`verify`, `run`, `compile-vu` e `refresh-runtime` usam o perfil Metal.
As reaberturas usam escala interna 1×, sem janela e com áudio de teste.
O verificador recusa o launcher truncado. Reaplicar o ZIP restaura o
executável e conserva sete arquivos de cache e persistência por SHA-256
e data de modificação. [C1054](evidence/macos-native-default-cli-c1054.json).
O teste de reparo C1059 repete `verify` e `run` com a CLI padrão antes e
depois da restauração do mesmo ZIP. Os dois replays em Metal com `web-recomp`
completam oito quadros e 40.402.403 ciclos, com cache e cartão intactos.
[C1059](evidence/macos-package-default-recovery-c1059.json).

O C1114 substitui o pacote `5e4574b` pelo `677d06f` na mesma instalação
macOS ARM64 preparada e offline. O verificador recusa o manifesto misto.
A migração manual preserva por SHA-256 e mtime os dois cartões de teste,
cinco arquivos de cache por jogo e um marcador. Os dois GoWs reabrem
em Metal 2× com os mesmos ciclos e contadores do GS após 1.500 quadros.
[C1114](evidence/macos-native-default-retail-upgrade-c1114.json).

O C1122 gera um ZIP ARM64 da `main` limpa em `7b4de2a`, reutiliza os insumos
Metal fixados do C1054 e inclui a correção de ponteiros VIF. O inventário de
5.533 arquivos, a assinatura ad hoc e a preparação em nova extração
passam. Os dois perfis recompilam a mesma ISO sintética e executam oito
quadros em Metal e com o renderer legado em software.
[C1122](evidence/macos-paired-cli-c1122.json).

O C1123 reabre os artefatos GS/Metal das duas atualizações em uma nova
extração do mesmo ZIP com as dependências de execução do pacote. `verify` e
`run` padrão selecionam os recibos reabertos, mantendo os hashes dos
executáveis, dados do cartão e inventário da instalação. Os seis replays
sintéticos completam oito quadros em 1×, 2× e 4×, sem janela e com
áudio de teste. [C1123](evidence/macos-metal-updated-replay-c1123.json).

O C1127 valida a atualização do C1122 para o ZIP ARM64 de `b644383` no
mesmo caminho de instalação. O verificador recusa uma sobreposição que
deixa o patch VIF da versão anterior. A reaplicação do ZIP íntegro
preserva 1.200 arquivos dos dois perfis Metal, incluindo AOT e cartões.
Em extração separada no mesmo Mac preparado, a CLI compila e executa
pelo `--legacy-gs` a fixture de parada do VIF. As 14 observações
conferem nos 800 bytes, com `PS2_GS=off` e SDL dummy.
[C1127](evidence/macos-vif-stop-package-c1127.json).

O C1132 gera o ZIP ARM64 de `bfd82b3` numa árvore limpa. Na extração
separada, o inventário confere 5.545 arquivos e a CLI passa na verificação
da assinatura ad hoc. A atualização e o reparo a partir do C1127
preservam 1.200 arquivos e verificam os dois caches GS/Metal. A CLI
extraída executa a fixture de erros VIF pelo `--legacy-gs` e confere os
1.600 bytes. [C1132](evidence/macos-vif-error-package-c1132.json).

O C1136 empacota a correção de espera do Metal em um ZIP ARM64 de
`b8cb4dd`. A extração confere os 5.549 arquivos e a assinatura ad hoc.
A atualização do C1132 no mesmo caminho conserva 1.200 arquivos privados
dos dois GoWs. O verificador rejeita uma sobreposição com o header Metal
antigo e aceita o reparo pelo ZIP íntegro. A CLI instalada atualiza os
dois runners pelo `refresh-runtime` padrão, usando o AOT registrado e
as fontes do pacote. Seis aberturas sem janela em Metal 1×, 2× e 4×
completam 600 quadros cada, com os cartões preservados. A sonda de
superfície compilada na instalação reproduz os três snapshots do C1135.
[C1136](evidence/macos-metal-drawable-package-c1136.json).

O TAR.GZ Linux x86_64 de `677d06f` abre e passa no reparo em um Debian
amd64 limpo em RAM. A atualização de `67a9c62` preserva os marcadores de
save e cache. Em outro ensaio, com ferramentas preparadas no Debian sob
Rosetta, os comandos comuns compilam, verificam e executam a ISO sintética
com Vulkan/Lavapipe. O SIGINT preserva o perfil e a retomada recompila a
VU gravada. O pacote reparado reabre pelo cache e roda em uma janela
X11 virtual. [C1055](evidence/linux-native-default-cli-c1055.json).

O C1128 restabelece a bancada Linux com Debian 12.15 amd64 via Rosetta,
sem rede e com o sistema de teste em RAM. O TAR.GZ de controle do C1055
confere 1.446 arquivos, recusa a CLI truncada e reabre após reaplicar o
pacote, com os dois marcadores de save e cache preservados.
[C1128](evidence/linux-diskless-preflight-c1128.json).

O C1134 gera o TAR.GZ Linux x86_64 de `bfd82b3`, a mesma revisão do ZIP
ARM64 C1132. Em Debian limpo e offline, confere os 1.519 arquivos, recusa
a CLI truncada e reabre após reparo, preservando os marcadores de save
e cache. A atualização de `67a9c62` preserva dois marcadores sintéticos
em um Debian preparado. Nesse ambiente, a CLI do TAR.GZ compila a ISO
sintética, retoma o `compile-vu` após cancelamento e atualiza o runtime
em Vulkan/Lavapipe. A reaplicação preserva sete arquivos de cache e
persistência, e a fixture abre em X11 virtual com SDL dummy.
[C1134](evidence/linux-x86-delivery-package-c1134.json).

O C1137 gera o TAR.GZ Linux x86_64 de `b8cb4dd`, a mesma árvore do ZIP
ARM64 C1136. Em Debian limpo, confere 1.523 arquivos e recupera a CLI
truncada. No Debian preparado, a atualização do C1134 no mesmo caminho
recusa o header Metal antigo e aceita o reparo pelo TAR.GZ íntegro. O
executável Linux tem o mesmo SHA-256 do C1134. A ISO sintética mantém os
ciclos e o hash da RAM em 1×, reabre em 2× e 4×, e roda em janela X11
virtual. O teste usa Vulkan/Lavapipe e SDL dummy, com oito arquivos do
perfil preservados, incluindo AOT e cartão.
[C1137](evidence/linux-x86-metal-aligned-c1137.json).

O ZIP macOS ARM64 e o TAR.GZ Linux x86_64 de `5726095` incluem o mesmo
patch de MFIFO do VIF1. O teste do ZIP atualiza a instalação anterior,
recusa o patch antigo, reaplica o ZIP e recompila o runtime a partir das
fontes do pacote. O resultado em Metal passa de 110 bytes divergentes
para 784 bytes exatos. Os dois GoWs reabrem em 1×, 2× e 4×. Em 2×,
os replays de Hydra e Rhodes somam 8.100 quadros e reproduzem as capturas,
o PCM e os estados finais do C1139. No Debian limpo, a extração confere
1.528 arquivos. Reaplicar o pacote recupera a CLI truncada e o patch
adulterado e preserva os marcadores de save e cache. No Debian preparado,
a ISO sintética compila a partir do TAR.GZ e confere os mesmos 784 bytes
em Vulkan/Lavapipe 1× e 2×, sem janela e com áudio dummy.
[ZIP ARM64](evidence/macos-mfifo-package-c1140.json) ·
[TAR.GZ Linux](evidence/linux-mfifo-package-c1141.json).

O ZIP ARM64 `266d241` leva a correção de profundidade ao componente
Metal compilado pela instalação extraída. A verificação estrita aceita
o launcher e as dependências assinadas do pacote. Uma alteração na
receita Metal é detectada, e reaplicar o ZIP restaura o arquivo e
preserva o marcador de save. A CLI padrão atualiza os dois GoWs e
verifica os cartões. GoW I carrega *The Path to the Oracle* pelo menu
e GoW II retoma Rhodes. Ao atualizar o cache pela mesma CLI, `compile-vu`
reduz de 2.608 a zero as chamadas interpretadas no save do balcão.
A repetição conserva ciclos, estado integral, 18 capturas e o cartão.
A validação usa assinatura ad hoc e áudio dummy. [C1150](evidence/macos-metal-alpha-package-c1150.json).

O C1056 usa uma extração do TAR.GZ de `677d06f` para verificar e reabrir os
caches de GoW I e GoW II criados pelo pacote `5e4574b`. A CLI mantém
seis arquivos de cache e persistência por jogo e repete os ciclos e
contadores em quatro reaberturas sem janela, em 1× e 2×.
[C1056](evidence/linux-retail-default-cache-c1056.json).

O ZIP Windows x86_64 C1057 usa `677d06f` com Direct3D 12.
Em Windows Server 2022 x64 limpo e offline, o teste verifica os 1.453
arquivos e reabre a CLI após reparo do executável truncado. A atualização de
`5e4574b` recusa o manifesto misto, restaura o manifesto anterior e reabre
a instalação antiga antes de aplicar o novo ZIP. O teste preserva os
marcadores de save e cache. Na primeira rodada WARP em QEMU TCG, a
compilação inicial atinge o limite de 900 s do teste.
[C1057](evidence/windows-native-default-package-c1057.json).

O C1063 repete o teste do mesmo ZIP em uma VM preparada e offline, em
um diretório de estado novo. A CLI padrão compila a ISO sintética e
verifica o perfil Direct3D 12/WARP. `compile-vu` retoma após o cancelamento
e `refresh-runtime` registra outro runner. As três execuções de oito
quadros mantêm os ciclos e a RAM. As chamadas VU1 interpretadas caem de
uma a zero. O cartão e o marcador de save ficam preservados. A prova usa
áudio dummy. [C1063](evidence/windows-native-default-warm-c1063.json).

O C1187 gera o novo ZIP Windows x86_64 em Windows Server 2022 x64
offline, a partir de `266d241`, mesma revisão do ZIP ARM64 e do
TAR.GZ Linux. O produtor reabre a CLI PE32+ AMD64 após o reparo e
preserva dois marcadores de persistência. Após o desligamento da VM,
o host confere o ZIP e as 1.548 entradas do inventário. O consumo em
VM limpa e a execução D3D12/WARP têm aceites próprios. [Produtor C1187](evidence/windows-x86-offline-producer-c1187.json).

Uma VM Windows x64 separada inicia pela base limpa. Uma conta offline
sem elevação abre a CLI e volta a abrir depois do reparo do executável
truncado a 128 bytes. Na atualização a partir de `677d06f`, a instalação
anterior reabre com o manifesto restaurado. A nova CLI abre após aplicar
os arquivos alterados e novos e o manifesto atualizado. Os dois marcadores
de persistência conservam hashes, tamanhos e datas.
A VM expõe o Microsoft Basic Display Adapter. WARP e áudio físico
têm aceites próprios. [VM limpa C1187](evidence/windows-x86-clean-consumer-c1187.json).

No ensaio D3D12/WARP com o ZIP `266d241`, o componente Direct3D 12
compila. O limite de 360 s interrompe a compilação do SDL2 no passo
187 de 276, antes da geração AOT e do primeiro quadro. A leitura offline
preserva o disco do ensaio e registra uma retomada com o mesmo ZIP e a
mesma sonda. O requisito de espaço ainda impede essa retomada.
[Diagnóstico C1187](evidence/windows-x86-warp-offline-diagnosis-c1187.json).

A qualificação do ZIP Windows agora exige a fixture de MFIFO em D3D12/WARP
com a CLI extraída. A sonda recompila a ISO própria e confere os 784
bytes, o motivo de parada e a escala efetiva em 1× e 2×. A CI conserva
os recibos e logs da sonda em um artefato separado do ZIP. A mesma sonda
passou em Metal e Vulkan/Lavapipe nos pacotes de `5726095`. A execução
Windows segue pendente na CI da revisão de entrega.
[C1145](evidence/native-package-mfifo-gate-c1145.json).

## Candidato local macOS

No checkout de desenvolvimento, `python3 scripts/package_macos.py` compila a
CLI, confere ARM64 e dependências de sistema, aplica assinatura ad hoc e
produz um ZIP em `dist/`. O inventário `package.json` registra SHA-256 e
permissões de cada arquivo, revisão de origem, alterações locais e licenças.
A verificação é de integridade em relação ao inventário; a autenticidade
exige obter o SHA do ZIP por um canal confiável.

O ZIP GS/Metal de `aeb6436` passou em extração nova no Mac ARM64. A ISO
própria completou descoberta, EE/VU AOT, boots em 1×/2×, retomadas integrais
em 1× e a recusa com diagnóstico se o Metal está indisponível. O build e
os boots correram com rede e leitura do checkout bloqueadas. O teste de
timeout observou os processos no host usando a mesma CLI e o mesmo runner
da extração. Os 4.783 arquivos foram verificados antes e depois do uso.
O pacote tem assinatura ad hoc. Instalação em outro Mac, janela e áudio
físicos e distribuição hospedada mantêm aceite separado.
[Isolamento no C170](evidence/macos-c170-consumer.json) ·
[Controles de cache adaptado](evidence/macos-stock-bootstrap-consumer.json).

O candidato local PS2 Reloaded 0.1.0 roda em macOS ARM64. O ZIP GS/Metal de
`c4ed8b1` e o recibo passam em `scripts/package_candidate.py --verify`.
A extração nova compila a ISO própria, reabre em 1×/2×, exercita
`compile-vu` e `refresh-runtime` e recupera uma cópia parcial do
executável preservando cartão, marcador e cinco arquivos AOT. A prova
usa Metal real sem janela e áudio dummy. O ZIP usa assinatura ad hoc.

A mesma CLI recompila GoW I e II em estados novos. Cada título completa
1.500 quadros em Metal 1× e 2×, com os mesmos ciclos nas duas escalas.
Os processos de build e execução usam a extração, com checkout e rede
bloqueados. As ISOs originais e os cartões ficam intactos. Campanha,
áudio físico e desempenho sustentado conservam seus critérios próprios.
[Pacote e execução dos GoWs](evidence/macos-metal-c4ed8b1-candidate.json).

Uma extração nova do ZIP Metal `4890034` usa os insumos fixados de um Mac
preparado e compila GoW I e II com rede e checkout bloqueados. Cada jogo reabre
pelo cache a 1× e 2× por 1.500 quadros por escala. Nos replays de 2.640 quadros
em Metal 2×, `compile-vu --native-gs` reduz as chamadas VU1 interpretadas a
zero na Hydra (572.905) e em Rhodes (29.686). Dentro de cada replay, estado
integral, capturas, PCM, cartão e ciclos coincidem. As execuções usam Metal
sem janela e áudio dummy. O ZIP tem assinatura ad hoc.
[Builds, atualizações e registros](evidence/macos-metal-4890034-candidate.json).

Em uma cópia descartável de `d2651f4`, a instalação recusou um inventário
misturado. A reaplicação com
`ditto` no mesmo caminho repôs os arquivos gerenciados. GoW I e II reabriram
pelos mesmos runners AOT em Metal 1×/2×, com os mesmos ciclos e cartões.
O teste automatizado de migração também conferiu a mesma mudança de
`d2651f4` para `2a10dd4` com uma ISO própria e o mesmo runner.
[Atualização dos GoWs C431](evidence/macos-2a10dd4-upgrade.json) ·
[Controle de migração C440](evidence/macos-metal-552ad17-candidate.json).

Na migração de `552ad17` para `c4ed8b1`, a instalação Metal preparada
recusou o manifesto misto, substituiu dez arquivos gerenciados e acrescentou
quatro. O mesmo runner em cache abriu em 1× sem janela e parou em oito
quadros e 40.402.403 ciclos antes e depois. Cartão, marcador e cinco
arquivos AOT mantiveram SHA-256 e mtime.
[Migração do pacote atual](evidence/macos-metal-package-upgrade-c4ed8b1.json).

A instalação nova de `d2651f4` obteve os insumos públicos pelos pins,
compilou GoW I e II com a rede bloqueada e
executou 1.500 quadros por escala em Metal 1×/2×, sem janela e com áudio
dummy. Os dois reabriram pelo cache com Homebrew e `/usr/local` bloqueados.
O Mac de teste tinha Git, Python e as ferramentas de linha de comando
da Apple. Os dois ZIPs têm assinatura ad hoc. Instalação em outro Mac e
confiança Apple mantêm aceite próprio.
[Instalação nova C425](evidence/macos-d2651f4-candidate.json) ·
[Provas CHCR e IPU_CMD](evidence/macos-7746dc8-candidate.json).

Depois de extrair em uma pasta gravável:

```sh
python3 scripts/package_macos.py --verify .
bash scripts/bootstrap.sh --dependencies-only
./ps2-reloaded doctor
./ps2-reloaded inspect "/caminho/para/seu-jogo.iso"
```

O bootstrap obtém somente dependências abertas fixadas e prepara ferramentas
em `.tools/`, `.cache/` e `.work/`. O modo `--dependencies-only` preserva a
CLI pronta e dispensa Rust/Cargo na instalação de consumo. Git, Python 3.11+
e Xcode Command Line Tools devem estar disponíveis no Mac. Builds locais
continuam exigindo espaço, compilador e a cópia do jogo do usuário.

O bootstrap coloca cada fonte na pasta definitiva após conferir o commit
fixado. Se o download falhar, corrija a conexão e repita o mesmo comando.
Se uma versão antiga deixou um checkout incompleto, o diagnóstico indica
qual pasta mover para outro local antes de tentar novamente.

Na extração nova do pacote GS/Metal, repita a prova logo após o bootstrap.

```sh
python3 scripts/gs_iso_smoke.py --consumer-project . --cli bin/ps2-reloaded \
  --source-archive share/gs-source/pcsx2-source.tar.gz
```

O teste gera sua própria ISO e verifica os compiladores originais do
bootstrap enquanto o build prepara o par adaptado.

Verifique o inventário antes da preparação: ferramentas, builds e testes
criam arquivos adicionais. Não mova caches/receipts já construídos para outra
pasta; eles registram caminhos absolutos. Cards são persistentes e precisam
ser preservados nas atualizações. [Persistência](memory-cards.md).

O macOS mantém uma cópia de execução por jogo, renovada e assinada a cada
abertura; bibliotecas válidas são reutilizadas por identidade. Logs e origens
continuam separados por sessão. [Contrato do staging](development.md#staging-de-execução-no-macos).


O candidato macOS também foi consumido com GoW II numa instalação externa
sem AOT prévio, com o checkout negado. O bootstrap preparou as três fontes
numéricas fixadas; ISO→EE/VU AOT→GS/Metal, VU incremental, refresh, snapshots
27 e cache 1×/2× preservam os resultados nos trechos comparáveis. A bancada
usa ferramentas instaladas; instalação limpa, escuta/janela e FPS permanecem
abertos. [Escopo GoW II](evidence/macos-gow2-consumer.json).

## Verificação após o bootstrap

`--verify` exige a extração intacta. Depois do bootstrap, use:

```sh
python3 scripts/package_macos.py --verify-installed .
```

Esse modo confere hashes, permissões e caminhos dos arquivos declarados no
inventário. Recusa links no arquivo ou em seus diretórios e mantém a validação
das fontes/shaders GS. Não percorre builds, caches, configurações adicionais
ou saves. Arquivos extras não são certificados; o inventário continua sem
substituir a autenticação do ZIP pelo canal de distribuição.

Para sobrepor uma versão, extraia-a em uma pasta separada e preserve o caminho
da instalação existente. Com os processos encerrados e os dois caminhos
em `PS2_NEW_PACKAGE` e `PS2_INSTALLED_PACKAGE`, a sequência é:

```sh
python3 "$PS2_NEW_PACKAGE/scripts/package_macos.py" --verify "$PS2_NEW_PACKAGE" &&
python3 "$PS2_NEW_PACKAGE/scripts/package_macos.py" --verify-installed "$PS2_INSTALLED_PACKAGE" &&
ditto "$PS2_NEW_PACKAGE" "$PS2_INSTALLED_PACKAGE" &&
python3 "$PS2_INSTALLED_PACKAGE/scripts/package_macos.py" --verify-installed "$PS2_INSTALLED_PACKAGE"
```

A conferência anterior interrompe a sequência quando o conteúdo gerenciado
foi modificado. A sobreposição usa o `ditto` do macOS; `.work/`, `.cache/`
e `.tools/` permanecem no mesmo local. O procedimento manual
sobre payload íntegro foi qualificado no mesmo caminho; não é um atualizador
automático. [Escopo](evidence/macos-gs4-update.json).

O par `338dd28` → `311863c` segue esse procedimento no Mac ARM64 preparado.
A sobreposição preserva 16.248 entradas privadas, incluindo os caches AOT
v27 e os cartões dos dois GoWs. As duas CLIs executam os mesmos runners em
Metal 1×/2×. Os ciclos EE por título coincidem nas oito aberturas headless
com limite de 1.500 quadros. [C370](evidence/macos-311863c-update.json).

A atualização de `311863c` para `1f90a74` no mesmo caminho preserva
16.251 entradas privadas, os caches v37 e as cópias dos cartões dos
dois GoWs. As oito aberturas repetem os mesmos runners e ciclos por
título e escala. Em um passo separado, `refresh-runtime` gera runners
que leem os checkpoints v37, completam os 300 quadros testados em Metal
2× e gravam em v47. O reparo também reinstala o payload íntegro ao
simular uma mistura de versões em um arquivo gerenciado.
[C380](evidence/macos-1f90a74-update.json).

Se a cópia for interrompida, a instalação pode conter arquivos de duas
versões e recusar a conferência inicial. Para repará-la, mantenha o pacote
de entrada íntegro e extraído separadamente, encerre os processos da
instalação e reaplique no mesmo caminho:

```sh
python3 "$PS2_NEW_PACKAGE/scripts/package_macos.py" --verify "$PS2_NEW_PACKAGE" &&
ditto "$PS2_NEW_PACKAGE" "$PS2_INSTALLED_PACKAGE" &&
python3 "$PS2_NEW_PACKAGE/scripts/package_macos.py" --verify-installed "$PS2_INSTALLED_PACKAGE"
```

O reparo verifica a entrada e repõe o payload gerenciado sem exigir que a
instalação parcial passe na conferência anterior. Saves, ferramentas e AOT
permanecem nos caminhos existentes. Cópias reais interrompidas e falha de
gravação foram conferidas no Mac preparado; GoW II abriu pelo cache em
1×/2× depois do reparo. Atomicidade, rollback automático, máquina limpa e
outros alvos mantêm aceite próprio. [Escopo](evidence/macos-update-recovery.json).

## Entradas GS/Metal no pacote

Para incluir o archive GS fixado e os três shaders Metal da versão instalada:

```sh
python3 scripts/package_macos.py --gs-source-archive "/caminho/pcsx2-original-source.tar.gz"
```

O empacotador confere revisão e SHA-256 antes de compilar a CLI. As fontes
abertas seguem em `share/gs-source/pcsx2-source.tar.gz`; os três `.metallib`,
em `share/gs-metal/v2.8.2`. Headers, oito dylibs originais e avisos das seis
bibliotecas seguem em `share/gs-macos`. As versões vêm de `pins.toml`; o
inventário `native/gs_wgpu/dependencies/macos/headers.json` fixa os headers.
`package.json.native_gs` vincula esses arquivos por SHA-256. O ZIP conserva
fontes/licenças do adaptador; o runner de cada jogo é construído localmente.

A chamada abaixo produz e qualifica o candidato em um checkout limpo no Mac ARM64.

```sh
python3 scripts/package_smoke.py --retain --work .work/m7-metal-proof \
  --source-archive "/caminho/pcsx2-original-source.tar.gz"
```

O produtor extrai o ZIP fora do checkout, prepara as dependências abertas
com o bootstrap e executa a ISO sintética com a CLI e o archive GS extraídos.
O teste confere retomadas integrais em 1×, as opções reais da CLI e o encerramento
dos processos. O recibo local de `--retain` vincula esses resultados ao ZIP.
[Pacote e consumo no Mac ARM64](evidence/macos-metal-producer.json).

Um pacote Metal já extraído também pode fornecer os insumos do produtor:

```sh
python3 scripts/package_smoke.py --retain --work .work/m7-metal-repack \
  --gs-input-package "/caminho/para/ps2-reloaded-macos-arm64"
```

O produtor confere o inventário da instalação indicada e os pins do
checkout atual. Reutiliza o archive GS, os shaders, os headers, as dylibs,
os avisos e CMake/Ninja desse pacote. A CLI e as fontes vêm do checkout atual.
O mesmo argumento funciona em `scripts/package_macos.py` para gerar o ZIP.
Os insumos continuam disponíveis fora do Homebrew, da instalação local do
PCSX2 e do ambiente Python usado para preparar CMake/Ninja. O produtor ainda
usa Rust, Python e as ferramentas de desenvolvimento do macOS instalados.

Cinco dylibs do conjunto atual declaram macOS 27.0 como versão mínima no
Mach-O. Esse é o piso dos insumos GS/Metal aceitos pelo produtor. No C189,
o teste bloqueia os caminhos locais desses insumos durante a produção e
confere os 4.008 arquivos por hash no ZIP retido. Uma extração nova passa
pelo bootstrap, build, boots a 1×/2× e retomadas integrais em 1×.
[Prova do pacote e escopo](evidence/macos-metal-pinned-inputs.json).

O ZIP ARM64 de `e198d62` passou em extração nova no Mac preparado.
A CLI usa os 4.008 insumos fixados para construir o runner de uma ISO
sintética. Passam as retomadas integrais em 1× e o encerramento no
timeout. Na mesma extração, uma segunda ISO sintética confirma as
192 leituras de EFU em Metal 1× e 2×. A CLI usa assinatura ad hoc.
A revisão do ZIP e do archive GS incluído confirma zero ocorrências dos
caminhos privados do checkout e da conta local.
[Recibo do ZIP](evidence/macos-e198d62-candidate.json) ·
[Candidato anterior, evidência local](evidence/macos-5526f6f-candidate.json).

Em estados novos fora do checkout, a mesma CLI recompila as ISOs de GoW I
e II e roda cada título sem janela em Metal 1×/2× por 1.500 quadros. Os
processos comerciais usam as ferramentas da extração preparada, com checkout
e rede bloqueados. Instalação em outro Mac, áudio físico e desempenho
sustentado mantêm testes próprios. [Execuções C215](evidence/macos-e198d62-candidate.json).

Depois de conferir o inventário e executar o bootstrap, o fluxo opt-in usa
as mesmas ações da CLI:

```sh
./ps2-reloaded build-gs auto share/gs-source/pcsx2-source.tar.gz --iso "/caminho/para/seu-jogo.iso"
./ps2-reloaded verify GAME_ID --native-gs
./ps2-reloaded run GAME_ID --native-gs --scale 2
```

Use em `GAME_ID` o `game_id` informado por inspect/build.

No pacote GS/Metal novo, Rust verifica o prefixo inteiro antes/depois do
build e CMake importa os caminhos explícitos, sem `pkg-config` ou busca no
Homebrew. Antes da ligação do componente/host, prepara cópias privadas e
assinadas das bibliotecas com install names relativos. O CMake usa essas
cópias também nas rodadas de descoberta; identidade e diretório ficam ligados
ao cache do componente. A finalização audita o fechamento real e reutiliza
o mesmo conjunto junto ao runner, com rpath relativo. O prefixo original e
os hashes de entrada permanecem intactos. Pacotes anteriores e o checkout
sem esse prefixo continuam usando as dependências instaladas.

Prefixo presente incompleto, adulterado ou com links é recusado; uma instalação
válida no desenvolvedor não encobre a falha. O pacote nativo também inclui
CMake 4.1.3 e Ninja 1.13.0, copiados das distribuições instaladas e fixados
por inventário. `bootstrap.sh --dependencies-only` verifica
`share/macos-build-tools` e prepara cópias privadas em `.tools`, sem baixar
CMake/Ninja. O binário CMake, seus recursos e avisos acompanham o pacote;
Git, Python 3.11+ e compilador/SDK Apple continuam como pré-requisitos.
SDL e recompiladores são construídos localmente. A execução pelo cache
dispensa essas ferramentas de build. O ZIP de origem limpa `28e176fc` completa
o primeiro build dos dois GoWs na mesma extração, sem AOT anterior por jogo,
e boots de 2.400 frames em 1×/2×. Construir GoW I preserva os dados de GoW II,
que reabre pelo cache; arquivos de trabalho CMake têm deltas explícitos.
Instalação em outro Mac, save/load ampliado, janela/áudio e desempenho
conservam aceite próprio. [Build, cache e limites](evidence/macos-fresh-install.json) · [Inputs GS](evidence/macos-gs-build-dependencies.json).

## Qualificação atual

Os candidatos base foram construídos em seus hosts e extraídos fora do
checkout. A CLI extraída executa versão/help, prepara as fontes fixadas,
diagnostica o estado das ferramentas e inspeciona uma ISO própria. A prova
preserva inventário, permissões, marcador de card e ownership dos processos.
[Revisões, hashes e escopo](evidence/framework-packages.json).

| Alvo | Formato | Confiança atual |
|---|---|---|
| macOS ARM64 | ZIP | Assinatura ad hoc |
| Linux x86_64 | TAR.GZ | Sem assinatura; bibliotecas e versões ABI registradas |
| Windows x86_64 | ZIP | Sem assinatura; imports PE registrados |

A CLI Windows de `ea78738` abriu sem o redistribuível MSVC na VM limpa.
O build e o runner ainda têm verificação própria de dependências em máquinas
de usuário. Os archives da CI são candidatos de entrega.
[Primeira abertura Windows](evidence/windows-clean-launch-2022.json).

O teste de pacote remove a instalação temporária ao encerrar e guarda em
`--work` os logs e relatórios de validação. Use `--keep-consumer` se o próximo
ensaio precisar do mesmo cache ou instalação. O caminho preservado aparece
em `consumer_directory` no resultado.

`package_smoke.py --retain` conserva o archive e seu recibo de produção em
uma pasta nova de `dist/ci/`, depois dos checks, exigindo fonte limpa. O
recibo vincula revisão, alvo, tamanho, SHA-256 e o escopo da prova. Os workflows
macOS, Linux e Windows estão configurados para reter esses dois arquivos
por sete dias no GitHub Actions. Caches, estados e cards ficam fora do upload.
O archive interno conserva as permissões do pacote.

Use `python3 scripts/package_candidate.py --verify DIRETORIO_RECEBIDO` de
uma origem confiável para conferir os dois arquivos. Esse check verifica a
integridade do transporte; depois da extração, `package_framework.py --verify`
confere inventário, permissões e executável nativo. Use o canal autenticado
para vincular o SHA-256 à revisão de origem.

O C432 baixou o artefato macOS ARM64 de `4d7ff89` da CI privada, conferiu o
SHA-256 informado pelo GitHub e verificou o ZIP interno, o recibo e os 941
arquivos gerenciados. A CLI recebida passou em `--version`, `--help`,
`doctor` e `inspect` fora do checkout. `inspect` passou após obter os três
pins públicos e voltar ao modo offline. Esse ZIP contém a CLI base. O
pacote GS/Metal permanece qualificado em ensaio local separado.
[Transporte C432](evidence/macos-hosted-candidate-4d7ff89.json).

Na revisão pública `1c37c26`, os artefatos macOS e Linux foram baixados,
vinculados aos respectivos SHA-256 e conferidos após a extração. O ZIP
macOS conserva os 1.508 arquivos e a CLI base abre em ARM64. O TAR.GZ
Linux conserva os 1.490 arquivos e a CI compila e executa uma ISO
sintética pelo GS/Vulkan com Mesa software. O ensaio também repara a
instalação e reabre o cache preservado. O GS nativo permanece uma opção
nesse pacote. O job Windows da mesma revisão encerrou na verificação da
suíte da CLI.
[Hashes e escopo](evidence/hosted-native-packages-1c37c26.json) · [CI do Linux](https://github.com/eventanilha82/ps2-reloaded/actions/runs/50953605530) · [CI do macOS](https://github.com/eventanilha82/ps2-reloaded/actions/runs/50953605547).

O ZIP ARM64 `77ce2b8` passa o bootstrap e o primeiro build de uma ISO sintética
em extração nova, com checkout indisponível e rede desativada após o
bootstrap. O cache reabre por oito quadros em 1× e 2×. Em 1×, a retomada
conserva o estado integral.
Em outra extração do mesmo ZIP, o teste da CLI confirma que o processo filho
encerra no deadline e um reparo manual preserva o cache e os dados
preparados para o teste. [Hashes e alcance](evidence/macos-c165-consumer.json).

A atualização no mesmo caminho com AOT dos dois GoWs e dados persistentes
tem qualificação própria. Instalação em outra máquina, atualização ampliada,
jogos nos demais hosts e dispositivos físicos permanecem abertos.
[Atualização anterior](evidence/macos-c60-update.json).

Uma extração isolada do ZIP Metal local até C589 confere 5.064 arquivos,
prepara as dependências públicas fixadas e executa uma ISO própria pela
CLI. A atualização incremental preserva a RAM e os ciclos
qualificados pelo ensaio, e a reaplicação do ZIP recupera o launcher
truncado, preservando sete arquivos de cache e persistência em hash e
mtime. [C590](evidence/macos-metal-c590-consumer.json).

O TAR.GZ Linux `f96a410` abre num ambiente Debian 12 amd64 novo e offline
via Rosetta. A conferência de 960 arquivos passa na extração, detecta um
arquivo truncado e volta a passar após reaplicar o mesmo pacote. Dois
marcadores próprios de cache e save preservam seus hashes.
[C591](evidence/linux-x86-clean-first-launch-c591.json).

O ZIP Metal C590 também compila os dois GoWs a partir das ISOs em leitura,
com rede e checkout bloqueados. As fontes VIF1/MFIFO compiladas correspondem
aos hashes de C589. Omitir `--spu2` registra e executa `web-recomp` nos dois
jogos. Os caches completam 1.500 quadros em 1× e 2× sem janela, com zero
erros do GS, zero chamadas interpretadas de VU1 e cartões preservados.
Áudio físico, transições de janela e progressão têm aceite próprio.
[C592](evidence/macos-metal-c592-retail.json).

Em Debian amd64 via Rosetta e com a VM offline, a CLI extraída de
`f96a410` seleciona `web-recomp` sem `--spu2`. Com uma ISO própria em
Lavapipe, a atualização incremental passa após cancelamento, e os três
replays de oito quadros mantêm a RAM, os ciclos e o cartão de teste.
[C594](evidence/linux-x86-default-spu2-c594.json).

O TAR.GZ Linux da árvore atual é gerado com Rust 1.100.0 em Debian amd64
via Rosetta, com rede desativada durante build e verificação. A extração
confere os 1.041 arquivos, abre versão/ajuda e diagnostica o runtime ausente
sem criar estado. A reaplicação recupera o README truncado, reabre a CLI e
preserva o marcador de save. [C595](evidence/linux-x86-current-package-c595.json).
O usuário confirma a abertura e o reparo no console de uma VM offline
com esse mesmo TAR.GZ. [C596](evidence/linux-x86-interactive-c596.json).

O TAR.GZ Linux da CI de `bae1ffe` abre em uma instalação limpa em memória,
com Debian 12.15 amd64 via Rosetta, sem rede nem ferramentas de build.
O C630 confere os hashes de 1.066 arquivos, versão, ajuda e o diagnóstico
do runtime ausente. Truncar o executável para 128 bytes impede a abertura
e causa uma divergência na verificação. Reaplicar o mesmo TAR.GZ recupera
o executável e a abertura, com hash, tamanho e mtime em segundos dos
marcadores sintéticos de save e cache preservados. A instalação em máquinas
de usuário mantém aceite próprio. [C630](evidence/linux-x86-ci-bae1ffe-clean-consumer-c630.json).

Com o TAR.GZ da CI de `7d01324`, o C677 repete a primeira abertura e o
reparo na VM offline. Os 1.106 arquivos passam na verificação antes e
depois do reparo. As duas entradas da CLI reabrem e os marcadores sintéticos
mantêm hash, tamanho e horário de modificação. A instalação e a execução
com hardware físico mantêm aceite próprio.
[C677](evidence/linux-x86-ci-7d01324-clean-consumer-c677.json).

A migração de `f96a410` para C595 no mesmo caminho conserva hash e mtime
de sete arquivos de cache e persistência. O cache anterior reabre por oito
quadros em Vulkan/Lavapipe. A CLI C595 registra `web-recomp` quando
`--spu2` é omitido e passa cancelamento, atualização da VU e refresh com
uma ISO própria. [C598](evidence/linux-x86-current-upgrade-c598.json).

O C601 extrai o mesmo TAR.GZ C595 em outro caminho e usa cópias verificadas
dos repositórios e das três fontes numéricas EE para preparar a instalação
offline. A CLI compila uma ISO própria com recompiladores novos, confirma
opções e abre janela X11 no Vulkan/Lavapipe com áudio dummy. Os snapshots
finais coincidem entre execução contínua e retomada em processo novo. A
VM e os 64 processos com recibos encerram. O inventário mantém 1.041 arquivos
verificados. [C601](evidence/linux-x86-current-cli-c601.json).

No C606, outra extração do TAR.GZ C595 compila GoW I e II a partir das ISOs
em leitura, em Debian amd64 via Rosetta. A CLI registra `web-recomp` sem
`--spu2` e verifica os dois perfis. Os caches completam 600 quadros em
1× e 2× com Vulkan/Lavapipe e áudio dummy. Os quatro runs preservam os
cartões e registram zero erros do GS. Os 305 arquivos do manifesto de
produção fora de `docs/` e `tests/` conferem com a árvore local.
[C606](evidence/linux-x86-current-retail-c606.json).

## Bibliotecas do GS/Metal

`build-gs` prepara cópias das oito dylibs efetivamente ligadas ao GS nativo,
incluindo Brotli e SharpYUV transitivos. Versões instaladas, hashes e avisos
estão fixados em `pins.toml`; nenhuma instalação global é feita. O build
confere o fechamento real, recusa dependência desconhecida/ambígua e conserva
os arquivos de desenvolvimento originais.

As cópias usam `@rpath`/`@loader_path`, recebem assinatura ad hoc e acompanham
o runner em diretório identificado por hash. O recibo verifica todos os
arquivos e avisos antes de executar. A preparação segue as
[orientações Apple para referências relativas](https://developer.apple.com/documentation/xcode/embedding-nonstandard-code-structures-in-a-bundle).

A prova sintética executa em 1×/2×/4× com leitura de Homebrew/cache GS negada.
Uma cópia fora do projeto também executa com origem e rede bloqueadas;
assinaturas e instruções das oito bibliotecas são conferidas. São testes
sem janela, com áudio dummy, que não aceitam fidelidade dos jogos ou FPS.
[Evidência e limites](evidence/macos-gs-libraries.json).

O runtime padrão e a opção GS/Metal conservam contratos separados.
O pacote GS4 tem qualificação local com dependências preparadas; adoção,
instalação limpa e distribuição confiável permanecem abertas.

## Critérios de entrega

O ZIP ARM64 de `d929ba5` passa em extração offline, recompilação e reparo
em um Mac preparado. GoW I e II compilam de ISOs em leitura. Os quatro
boots de 1.500 quadros em Metal 1× e 2× repetem os ciclos, contadores do GS
e da VU1 do C838, com os cartões e caches preservados. A medição usa
áudio dummy e execução sem janela. [C861](evidence/macos-arm64-delivery-package-c861.json).

O C867 atualiza a instalação preparada de `274537b` para `d929ba5`. A
verificação recusa o manifesto misto. Após aplicar o ZIP, a CLI reabre
o cache sintético com os mesmos ciclos e preserva sete arquivos, incluindo
o cartão de memória. A mesma instalação passa pelos testes de opções e
atualização incremental. [C867](evidence/macos-arm64-delivery-consumer-c867.json).

O ZIP macOS ARM64 de `9160551` gera e reabre os perfis de GoW I e II
em Metal 1× e 2× a partir de extração isolada no Mac preparado.
O binário do launcher coincide com o de `d929ba5` e a assinatura ad hoc
passa na verificação estrita. Na atualização de `d929ba5` para `9160551`, o
manifesto misto é recusado e a reabertura conserva o cartão e o cache do
teste sintético. A CLI extraída encerra o grupo nativo com `--timeout 3`
e retoma o build incremental depois de um cancelamento real.
[C890](evidence/macos-arm64-current-delivery-c890.json) ·
[C892](evidence/macos-arm64-current-consumer-c892.json).

O TAR.GZ Linux x86_64 de `d929ba5` passa em atualização desde `67a9c62`.
Um Debian amd64 limpo, sem rede e sem disco persistente, confere os 1.272
arquivos e reabre a CLI após reparar o executável truncado. Uma sessão
separada em Debian sob Rosetta reproduz 29 casos sintéticos CRT em
Vulkan/Lavapipe. [C864](evidence/linux-x86-delivery-package-c864.json).

O C866 recompila GoW I e II das ISOs pelo mesmo TAR.GZ em Debian amd64
offline. Os quatro boots sem janela em 1× e 2× completam 600 quadros por
execução com Vulkan/Lavapipe e áudio dummy. O inventário, os cartões e o
cache dos dois jogos passam após a execução.
[C866](evidence/linux-x86-delivery-retail-c866.json).

O C868 verifica as opções e o ciclo incremental da CLI do mesmo TAR.GZ
em uma cópia APFS da VM Debian. O inventário continua íntegro após os
testes e a VM encerra antes da retirada do disco descartável.
[C868](evidence/linux-x86-delivery-cli-c868.json).

O C891 produz o TAR.GZ Linux x86_64 de `9160551`. A migração desde
`67a9c62` recusa a instalação mista e preserva dois marcadores de teste.
Um Debian amd64 novo, sem disco persistente e sem rede, confere 1.298 arquivos
e reabre a CLI após reparar o launcher truncado. A extração preparada
em Debian sob Rosetta passa 29 casos sintéticos em Vulkan/Lavapipe.
[C891](evidence/linux-x86-current-delivery-c891.json).

O C893 recompila GoW I e II pela CLI do mesmo TAR.GZ no Debian offline.
As quatro reaberturas pelo cache completam 600 quadros em 1× e 2×, com
Vulkan/Lavapipe e áudio SDL dummy. Ciclos e contadores do GS coincidem
com o C839. Os oito grupos de processos encerram normalmente e os
cartões, os caches e o inventário da instalação são preservados.
[C893](evidence/linux-x86-current-retail-c893.json).

O C895 testa as opções da CLI e o AOT incremental no mesmo disco Debian.
A CLI encerra o grupo do runner com `--timeout 3`. O build interrompido é
retomado e reduz as chamadas VU1 interpretadas de uma para zero, com iguais
RAM e ciclos nas execuções qualificadas. Os 31 grupos de processos dos
dois testes encerram. O cartão e o inventário passam na conferência final.
[C895](evidence/linux-x86-current-cli-c895.json).

O C889 compila o ZIP Windows x86_64 de `9160551` com MSVC, em uma VM
sem rede. Em Windows Server 2022 x64 limpo, a CLI PE32+ AMD64 abre sem
elevação, sem ferramentas de build e sem redistribuível VC x64 detectado.
O teste confere 1.305 arquivos, repara o launcher truncado e recusa a
instalação mista. Restaurar o manifesto original de `274537b` permite
revalidar a instalação anterior e reabrir a CLI. A atualização gerenciada
preserva os marcadores de teste e reabre a nova CLI. Em outra VM offline,
o mesmo launcher compila a fixture VU1 e reabre o cache em D3D12/WARP.
Passam cinco casos e os 1.504 bytes do mailbox conferem. A retomada dura
oito quadros sem janela, com áudio dummy e zero chamadas VU1 interpretadas.
[C889](evidence/windows-x86-current-delivery-c889.json).

O C894 usa a CLI do ZIP C889 para inspecionar, compilar e verificar GoW I
e II em perfis novos numa VM preparada e offline. As quatro aberturas
pelo cache completam 300 quadros em D3D12/WARP e SDL dummy. Em cada
título, 1× e 2× produzem os mesmos ciclos e qwords do GS, de acordo com
C829/C852. Os cartões de teste e os discos em leitura são preservados.
O convidado encerra normalmente e a receita permite recriar a VM.
[C894](evidence/windows-x86-current-retail-c894.json).

O candidato macOS tem assinatura ad hoc para testes locais. Um canal que
exija notarização precisa de assinatura Developer ID, aceite da Apple e
validação do pacote notarizado. A identidade segue indisponível neste host.

Os pacotes x86_64 passam pela instalação e atualização nas VMs de CI
com uma ISO própria, GPU por software e áudio dummy. GoW I e II também
abrem em VMs preparadas com Vulkan/Lavapipe e D3D12/WARP. Instalação em
máquina de usuário e GPU e áudio físicos seguem em validação.
[Linux](evidence/linux-x86-retail-local-vm.json) ·
[Windows GoW I](evidence/windows-x86-package-f96a410-retail-gow1-vm.json) ·
[Windows GoW II](evidence/windows-x86-package-f96a410-retail-gow2-vm.json).

[Evidência do pacote](evidence/macos-package.json) ·
[Plataformas e jogos](compatibility.md) · [Plano mestre](master-plan.md).
