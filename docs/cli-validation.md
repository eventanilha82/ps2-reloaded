# Contrato e cobertura da CLI

**Português (Brasil)** · [English](en/cli-validation.md)

O inventário segue os comandos de [main.rs](../crates/launcher/src/main.rs).
A evidência distingue sintaxe, efeito no host, execução PS2 própria e jogos.
Cada resultado mantém sua revisão e plataforma; a cobertura global da M7
continua aberta.

No conjunto `9160551`, as CLIs extraídas de macOS e Linux repetem a
matriz sintética de opções e o ciclo incremental. O prazo de 3 s encerra
o grupo observado do runner. O build cancelado é retomado e as execuções
passam de uma chamada VU1 interpretada para zero, com RAM, ciclos e cartão
preservados. A CLI Windows abre numa VM limpa offline, com reparo e
atualização verificados. Em uma VM preparada, o mesmo launcher Windows
compila e verifica a fixture VU1 e reabre o cache com D3D12/WARP, com
zero chamadas interpretadas em oito quadros.
[Metal](evidence/macos-arm64-current-consumer-c892.json) ·
[Vulkan](evidence/linux-x86-current-cli-c895.json) ·
[Instalação e WARP](evidence/windows-x86-current-delivery-c889.json).

No C894, o mesmo ZIP Windows passa em `inspect`, `build-gs auto --iso` e
`verify --native-gs` com as duas ISOs. O comando `run --native-gs`
reabre os perfis em 1× e 2×, com `--headless --frames 300 --timeout 1200`
e D3D12/WARP. Os dez comandos terminam sem processos remanescentes.
[C894](evidence/windows-x86-current-retail-c894.json).

O C984 repete `inspect`, `build-gs auto --iso` e `verify --native-gs`
para GoW I e II no ZIP Windows `5e4574b`. A CLI reabre cada cache em 1×
e 2× com `--headless --frames 300 --timeout 1200`. Os dez recibos
confirmam o encerramento dos processos. [C984](evidence/windows-x86-aligned-retail-c984.json).

Em `9fcb76b`, a CLI extraída dos pacotes x86_64 passa em ISO sintética
na CI, incluindo atualização incremental e recuperação. A primeira
abertura e o reparo do pacote passam em VMs limpas e offline com Debian
amd64 e Windows Server 2022 x64. [Recibos x86_64](evidence/m7-x86-clean-vms-9fcb76b.json).

Em `10aa92c`, a CLI extraída dos três pacotes abre fora do checkout.
No Windows Server limpo, responde a `--version` e `--help` sem
elevação. Em Debian sob Rosetta, o reparo restaura a CLI e a atualização
preserva os marcadores sintéticos de save e cache. No Mac, a instalação
atualizada também reabre a fixture pelo cache GS/Metal.
[Recibos dos três pacotes](evidence/native-packages-10aa92c.json).

Os pacotes macOS ARM64 e Linux x86_64 de `67a9c62` conferem as opções
com a CLI extraída e a ISO própria. Os quatro casos param em 1, 5, 8 e 8
quadros, nas escalas 1×, 1×, 3× e 8×. A descoberta compara uma rodada com
duas sob o teto de três. O prazo de 3 s encerra o runner observado e seu
grupo. Os dois backends são testados sem janela, com áudio dummy.
[Metal](evidence/macos-arm64-current-cli-c785.json) · [Vulkan](evidence/linux-x86-current-cli-c786.json).

O C851 repete a matriz da CLI incluída no ZIP ARM64 `274537b`. Os quatro
casos param em 1, 5, 8 e 8 quadros nas escalas 1×, 1×, 3× e 8×. O teste
compara uma rodada AOT com duas e observa o encerramento do runner e de seu
grupo após o prazo de 3 s. O cache e a ISO sintética permanecem íntegros.
[C851](evidence/macos-metal-aligned-cli-c851.json).

Os pacotes de `d929ba5` repetem a abertura e a recuperação da CLI em
macOS ARM64 e Debian amd64. A CLI Metal compila GoW I e II e reabre os
perfis em 1× e 2×. A CLI Linux recompila a ISO sintética de CRT. O replay
em Vulkan/Lavapipe confere 29 casos. A mesma CLI Linux compila os dois GoWs
em estado novo, verifica os perfis e reabre em 1× e 2×, com 600 quadros
por execução.
[Metal](evidence/macos-arm64-delivery-package-c861.json) · [Vulkan](evidence/linux-x86-delivery-package-c864.json) · [GoWs no Linux](evidence/linux-x86-delivery-retail-c866.json).

Os dois pacotes de `d929ba5` também passam na matriz da CLI com a ISO
sintética. Os quatro casos param em 1, 5, 8 e 8 quadros nas escalas 1×, 1×,
3× e 8×. O timeout de 3 s encerra o runner observado e seu grupo. O ciclo
incremental cancela um build iniciado, repete a operação e atualiza o runtime.
Cada ambiente preserva RAM, ciclos e cartão nas reaberturas. O Metal usa
`pcsx2` e o Vulkan/Lavapipe usa o padrão `web-recomp`. Em um controle
adicional com o script corrigido e o mesmo launcher do ZIP, seis recusas
de limites e um timeout têm código esperado e observado iguais a 1.
[Metal](evidence/macos-arm64-delivery-consumer-c867.json) · [Vulkan](evidence/linux-x86-delivery-cli-c868.json).

No Windows x86_64, a CLI extraída de `67a9c62` passa em `build-gs auto --iso`,
`verify --native-gs` e `run --native-gs --headless --scale 1 --frames 8 --timeout 180`
com uma ISO sintética. Omitir `--spu2` seleciona `web-recomp`. O teste usa
WARP e áudio dummy em uma VM preparada.
[Direct3D 12](evidence/windows-x86-current-vu-c784.json).

Com a mesma CLI, `build-gs auto --iso` registra GoW I em estado novo
com as dependências nativas preparadas. `verify --native-gs` passa e
`run --native-gs --headless --frames 300 --timeout 1200` reabre o cache
em 1× e 2× com `--scale`. O C801 confere o motivo de parada, o cartão
e o encerramento de cada processo. GoW II passa em `inspect`. O monitor
interrompe o build após o anúncio de recompilação AOT, pelo espaço
livre do host.
[C801](evidence/windows-retail-zip-c801.json).

No ZIP de `274537b`, `build-gs auto --iso` e `verify --native-gs`
passam para os dois GoWs em perfis novos. `run --native-gs` reabre GoW I
em 1× e GoW II em 1× e 2× no limite de 300 quadros. A consulta de processos
da bancada expirou antes de lançar GoW I em 2×. Os boots usam WARP.
[C829](evidence/windows-x86-aligned-retail-c829.json).

O C852 reabre GoW I em 2× pelo mesmo cache do ZIP Windows. O runner
completa 300 quadros com os mesmos ciclos e qwords do GS de 1×.
O recibo no disco da VM confirma o encerramento da CLI apesar do
código ausente na leitura do supervisor PowerShell. [C852](evidence/windows-x86-aligned-gow1-scale-c852.json).

| Superfície | Efeito conferido | Cobertura restante |
|---|---|---|
| `--project`, `PS2RECOMP_PROJECT`, `--state-dir` | Mac, Linux e Windows confirmam seleção por ambiente fora da pasta do projeto, precedência explícita e estado isolado com a CLI extraída. Os três hosts exercitam caminhos Unicode. O padrão de estado tem fixture de processo. | Instalação em máquina limpa e combinações com jogos. |
| `-h`/`--help`, `-V`/`--version` | Aliases na suíte CLI compartilhada; dez snapshots e execução da CLI extraída dos pacotes. | Preservar a superfície ao acrescentar modos/opções. |
| `inspect ISO` | Identidade genérica/conhecida, ELF, hashes, entrada somente leitura e recusas de metadados inválidos. | A identidade alimenta a matriz de compatibilidade por edição. |
| `build ISO --frames N --rounds N` | O ZIP macOS `5e4574b` compila uma ISO sintética pelo fluxo ordinário com limite de dois quadros por rodada e teto de duas rodadas. O C1016 confere a retomada após `refresh-runtime` e `compile-vu`. O TAR.GZ Linux recusa o build ordinário pela ausência de wgpu-native. [C1016](evidence/macos-arm64-ordinary-cli-c1016.json) · [C1032](evidence/linux-x86-cli-routes-c1032.json) | Adoção do fluxo nativo no comando padrão, prova equivalente no Windows e cobertura ampliada de jogos. |
| `build-gs GAME ARCHIVE --iso ISO --frames N --rounds N` | Descoberta/AOT/registro próprios nos três hosts. `auto` dispensa cadastro do título. Mac e Linux comparam uma rodada à convergência em duas, sob teto três. Limites inválidos recusados antes de criar estado. | Ampliar a cobertura de jogos comerciais no modo direto. |
| `build-gs GAME ARCHIVE` | Importação de AOT Mac com vínculo de headers, preservação do build ordinário e artefato separado. | Importação em outros hosts não é implementada. |
| `build-gs --dependency-archives DIR` | A CLI do ZIP Windows prepara GS/SDL pelas fontes fixadas. A ausência recusa antes do staging. Os demais hosts recusam a opção. | Instalação em máquina limpa e cobertura de jogos. |
| `build-gs --spu2 MIXER` | Ambos os mixers passam nos componentes Mac e no ZIP Windows `bae1ffe` com ISO própria, D3D12/WARP e áudio dummy. Omitir `--spu2` seleciona `web-recomp` nesse ZIP Windows, nos TAR.GZ Linux `f96a410` e C595 com ISO própria e no ZIP Metal C590 com os dois GoWs. Um mixer inválido é recusado antes de criar estado. [C568](evidence/macos-metal-default-spu2.json) · [C592](evidence/macos-metal-c592-retail.json) · [C594](evidence/linux-x86-default-spu2-c594.json) · [C598](evidence/linux-x86-current-upgrade-c598.json) · [C625](evidence/m7-bae1ffe-hosted.json) | Áudio dos jogos e dispositivos físicos. |
| `run GAME --native-gs --headless --frames N --timeout S --scale N` | Os três pacotes conferem limites de 1/5/8 quadros e escala padrão 1×. Mac/Linux exercitam 1×/3×/8× e o prazo de 3 s em grupos POSIX. Windows exercita 1×/2×/3× e o prazo de 5 s com Job nos dois mixers. Os testes confirmam precedência sob ambiente conflitante e recusas antes de lançar. | Janela/áudio/FPS reais e escalas/cenas dos jogos comerciais. |
| `run GAME` | Caminho ordinário preservado; escala pelo manifest, integridade e staging têm provas próprias. | Aceite final após adoção do GS nativo e cobertura por plataforma. |
| `verify GAME [--native-gs]` | Hashes, arquitetura e recursos/bibliotecas do artefato; controles de corrupção nos três hosts. | Manter a verificação alinhada às próximas origens de build. |
| `--legacy-gs` | No ZIP ARM64 `677d06f`, `verify` distingue os dois perfis comerciais de GoW I e II e recusa a ausência do recibo selecionado. `run` reabre os dois caches Web Recomp em 1× e 2× por 300 quadros, sem janela. [C1097](evidence/macos-retail-paired-legacy-selector-c1097.json) · [C1099](evidence/macos-retail-legacy-reopen-c1099.json) | Sessões comerciais prolongadas. |
| `compile-vu GAME RECORDINGS`, `refresh-runtime GAME` | Sem seletor, seguem o perfil padrão do pacote. Com `--native-gs --source-archive`, atualizam em estágio separado. No Windows, passe também `--dependency-archives DIR` para a seleção explícita. Os três pacotes conferem VU 1→0→0, RAM/ciclos e cancelamento/retry em ISO própria. O ZIP Windows usa `pcsx2` nessa prova. Os GoWs também têm continuações curtas em Metal. | Cobertura ampliada de jogos e distribuição. [ISO própria](evidence/native-package-incremental.json) · [Windows](evidence/windows-x86-package-8fa50bb.json) · [GoW I](evidence/gow1-native-iso-lifecycle.json) · [GoW II](evidence/gow2-native-iso-lifecycle.json) |
| `doctor` | Estados reais dos mesmos caches nos três hosts; leitura sem preparo ou alteração de estado. | Readiness ampliada de distribuição e instalação limpa. |
| `prepare-runtime-sources` (bootstrap, oculto) | Obtenção/verificação da fonte numérica fixada pelo comando público nos fluxos de preparo. | Instalação limpa e cobertura da preparação no pacote final. |

No ZIP ARM64 `677d06f`, os comandos comuns usam os insumos GS incluídos.
O C1054 registra uma ISO sintética com `build`, reabre com `run`, grava o
programa VU1 interpretado e atualiza com `compile-vu` e `refresh-runtime`.
O SIGINT preserva o perfil selecionado e a repetição reduz as chamadas VU1
interpretadas de uma a zero. RAM, ciclos e cartão coincidem nas três
reaberturas. `verify` usa o recibo nativo e `--legacy-gs` continua exigindo
um recibo Web Recomp. [C1054](evidence/macos-native-default-cli-c1054.json).

Com o mesmo ZIP, o C1058 verifica e executa os caches dos dois GoWs pelo
fluxo padrão em GS/Metal. Em ISO sintética, a seleção explícita
`--legacy-gs` reabre um build Web Recomp existente, preserva seu marcador
de save e alcança `Exit` com os valores EE de referência.
[C1058](evidence/macos-retail-default-cache-c1058.json).

Na atualização macOS ARM64 C1114, `verify` e `run` usam `--native-gs`
com o pacote `5e4574b`. Após instalar `677d06f` no mesmo caminho,
os comandos padrão selecionam os mesmos caches GS/Metal de GoW I e II.
Os quatro boots de 1.500 quadros em 2× preservam os cartões de teste.
[C1114](evidence/macos-native-default-retail-upgrade-c1114.json).

No C1122, o ZIP ARM64 `7b4de2a` cria os dois perfis da mesma ISO sintética
com `build` e `build --legacy-gs`. Os dois selecionam o mesmo cartão. As
atualizações do legado em software preservam ciclos, RAM e o perfil Metal.
A entrada VU1 gravada antes dessas atualizações deixa de ser gravada
depois, com o valor 37 preservado no programa de teste. As atualizações
padrão registram e verificam os dois artefatos Metal e preservam o perfil
legado.
[C1122](evidence/macos-paired-cli-c1122.json).

No C1123, `run` usa a CLI extraída do mesmo ZIP para executar o controle
em 1×, o perfil após `compile-vu` em 1× e 2× e o perfil após
`refresh-runtime` em 1×, 2× e 4×. Todos completam oito quadros e
40.402.403 ciclos com a mesma RAM e o cartão de teste preservado. As
chamadas VU1 interpretadas passam de uma no controle a zero após as
atualizações. [C1123](evidence/macos-metal-updated-replay-c1123.json).

O C1097 extrai o ZIP ARM64 `677d06f` e reúne os dois perfis verificados de cada
GoW em estado isolado. `verify` seleciona GS/Metal por padrão e
`--legacy-gs verify` valida Web Recomp. A ausência do recibo selecionado
e o conflito entre seletores retornam erro. Os 58 arquivos preexistentes
conservam hash e mtime. [C1097](evidence/macos-retail-paired-legacy-selector-c1097.json).

O C1099 usa a CLI do mesmo ZIP para reabrir cada cache comercial com
`--legacy-gs run`. As quatro execuções em 1× e 2× param no limite de
300 quadros, com WebGPU ativo no Apple M4 e cartões preservados. Dois
controles GS/Metal em 1× registram contagens de ciclos distintas.
[C1099](evidence/macos-retail-legacy-reopen-c1099.json).

O C1075 repete `verify` e `run` após atualizar o cache de GoW I com
`compile-vu` no mesmo ZIP. Em estado separado, `refresh-runtime` recompila
o controle a partir do cache original. A CLI usa GS/Metal nos dois
perfis, com boots de 300 quadros que preservam os cartões de teste.
[C1075](evidence/gow1-hydra-native-default-vu-aot-c1075.json).

O TAR.GZ Linux x86_64 da mesma revisão repete o ciclo com Vulkan/Lavapipe.
Os comandos comuns conservam o cartão, e as três aberturas em 1× repetem
os ciclos e os hashes de RAM observados no Mac. O teste adicional abre o
mesmo perfil em X11 virtual. [C1055](evidence/linux-native-default-cli-c1055.json).

O ZIP Windows x86_64 C1057 da mesma revisão ativa Direct3D 12 como padrão
no manifesto. A CLI extraída abre com `--version` e `--help` e volta a abrir
após o reparo. Em VM preparada, o C1063 passa o build, o cancelamento e a
retomada de `compile-vu`, o `refresh-runtime` e o `verify` com a ISO
sintética em WARP. A janela, o áudio físico e a matriz completa de opções
têm aceites próprios. [C1057](evidence/windows-native-default-package-c1057.json) ·
[C1063](evidence/windows-native-default-warm-c1063.json).

## Descoberta e cobertura AOT

`--frames` e `--rounds` limitam a exploração. A origem registra a parada
observada; os contadores e os resultados da execução posterior conferem a
cobertura. No programa próprio, uma rodada descobre o salto EE e deixa uma
chamada VU interpretada. A segunda rodada registra a VU e permite seu AOT,
com zero chamadas interpretadas. As quatro palavras FIFO e o inteiro VU
permanecem iguais nesse conjunto; estado/timing completos têm gates próprios.

Os perfis ordinário e nativo mantêm receipts distintos. No Mac, atualizar um
ordinário e executar `build-gs` sem `--iso` reimporta seu AOT. O perfil direto
usa a continuação explícita `--native-gs --source-archive`: origem v3 com
descoberta inicial e AOT atual separados. O pipeline original refaz EE/VU
sem explorar novamente; os inputs, artefato anterior e saves são preservados.
A qualificação incremental Mac não encerra a matriz M7.

No pacote ARM64 `7746dc8`, a CLI extraída executa `build-gs auto --iso`
com GoW I e aplica `compile-vu --native-gs` ao perfil registrado. O controle
com uma gravação truncada conserva o cache anterior. Os dois artefatos
passam em `verify --native-gs`, e `run --native-gs` reabre o atualizado
de 1× a 4× sem recompilar. [C420](evidence/macos-athens-vu-package.json).

No C1038, uma extração nova do ZIP ARM64 `5e4574b` identifica GoW II com
`build-gs auto --iso`. A CLI recusa uma gravação VU1 truncada com a
seleção e o cartão intactos. Depois, aplica 206 entradas válidas com
`compile-vu --native-gs`. Quatro processos novos de `run --native-gs`
reabrem o cache de 1× a 4×, sem criar outro build. Cada abertura chega
ao limite de 1.500 quadros, com os mesmos ciclos e qwords GIF.
[C1038](evidence/macos-rhodes-native-package-c1038.json).

O teste de consumo Linux e Windows também exige a continuação de um perfil
nativo registrado pelo pacote extraído. Uma ISO própria gera uma gravação VU.
O teste cancela a primeira compilação após observar o preparo, repete com
a mesma gravação e aplica `refresh-runtime`. As três aberturas comparam
quadros, ciclos, RAM integral e cartão. Linux observa grupos POSIX. Windows
exige o encerramento da árvore do Job e usa os arquivos de dependências
extraídos. O controle ARM64 passou em Metal com o mixer PCSX2.
O TAR.GZ Linux de `3983c6a` passou com Lavapipe e o mixer PCSX2.
O ZIP Windows de `8fa50bb` passa a mesma atualização com D3D12/WARP e
o mixer `pcsx2`. [Prova Windows](evidence/windows-x86-package-8fa50bb.json).
[C423](evidence/native-package-incremental.json) · [C436](evidence/linux-x86-package-3983c6a.json).

Na produção de um novo pacote Linux, o teste incremental omite `--spu2`
na chamada à CLI. A bancada de migração passa `pcsx2` explicitamente ao
script do pacote anterior. A reprodução com o script `f96a410` confirma
que o parser aceita `pcsx2` e recusa o valor `default` usado pelo novo
driver de teste. A regressão de recibos passa no Mac. O driver atual,
executado com a CLI extraída de `f96a410`, confirma que `web-recomp` foi
selecionado e permanece após `compile-vu` e `refresh-runtime`.
[C579](evidence/package-incremental-legacy-spu2-c579.json) · [C594](evidence/linux-x86-default-spu2-c594.json).
O C598 repete o ciclo com o TAR.GZ C595 após migrar a instalação no mesmo
caminho. Os três perfis registram `web-recomp` e os replays mantêm RAM,
ciclos e cartão. [C598](evidence/linux-x86-current-upgrade-c598.json).

O C681 usa a CLI extraída do ZIP Metal `7d01324` em um Mac preparado.
`compile-vu --native-gs --source-archive` acrescenta 18 programas ao
perfil de GoW I. `verify --native-gs` aceita as duas origens. O replay em
Metal 2× confere ciclos, estado, PCM, seis imagens e cartão.
[C681](evidence/gow1-hydra-long-route-aot-c681.json).

## Reprodução

Depois de preparar o programa próprio com
[gs_iso_smoke.py](../scripts/gs_iso_smoke.py), use seu `state` e ID genérico:

```sh
python3 scripts/cli_options_smoke.py --project . --cli CAMINHO_DA_CLI \
  --state ESTADO_PROPRIO --game ID_PROPRIO --source-archive ARCHIVE_GS \
  --work NOVO_DIRETORIO
```

O teste aceita as duas variantes fixadas da ISO própria, com `BOOT2` padrão
ou de caixa mista, e confere o hash da imagem contra o receipt. A execução
usa áudio dummy e segue sem janela.
Ele reutiliza a supervisão existente, preserva cinco arquivos de cache de cada
perfil e remove seu dump temporário de RAM. A observação de PID cobre o
runner real; o teste falha se precisar limpar um grupo que o deadline deixou
vivo. A limpeza de falha tem prazo, registra TERM/KILL e confirma a ausência
final de PID/PGID. O controle passa no Mac ARM64 com Metal e em Linux x86_64
com o ICD Lavapipe instalado. Jogos, FPS, AV e campanhas seguem os gates M5/M6.

O ZIP macOS `1c055c0` passou pelos controles de quadros, 1×/3×/8×, descoberta
e timeout com a variante de caixa mista e o teste incluído no próprio ZIP.
O supervisor observou o grupo de processos enquanto o binário rodava isolado
e sem rede. O inventário permaneceu íntegro. [Prova do pacote](evidence/macos-stock-bootstrap-consumer.json).

O gate do pacote Linux executa esse teste pelo script da instalação
extraída, com a CLI e o estado próprios. A retenção do candidato exige
o relatório do host x86_64 e os hashes do script, da CLI e do resultado.
O TAR.GZ Linux de `3983c6a` passou com a ISO própria.
[Integração e escopo](evidence/linux-package-cli-options-gate.json) ·
[Resultado da CI](evidence/linux-x86-package-3983c6a.json).

O TAR.GZ `5e4574b` repete em Debian offline as paradas de 1/5/8/8 quadros,
as escalas 1×/1×/3×/8× e o controle `--timeout 3`. O retorno da CLI foi
observado após 3,85 s, com o grupo do runner encerrado.
A atualização incremental com ISO sintética retoma após cancelamento,
reduz as chamadas VU1 de uma para zero e preserva RAM, ciclos e cartão.
O inventário fica íntegro em Vulkan/Lavapipe com SDL dummy.
[C980](evidence/linux-x86-aligned-cli-c980.json).

No C1032, a mesma CLI e a mesma ISO sintética confirmam a diferença entre
os comandos. `build ISO` para na biblioteca estática wgpu-native ausente
e deixa a ISO e os artefatos selecionados íntegros. `run GAME --native-gs`
reabre o build C980 em Vulkan/Lavapipe, para no limite de oito quadros e
confere o boot, as quatro palavras FIFO e o resultado VU1 do programa.
[C1032](evidence/linux-x86-cli-routes-c1032.json).

O ZIP ARM64 `5e4574b` repete as paradas de 1/5/8/8 quadros em 1×/1×/3×/8×
e confirma a precedência de `--project`, os limites de descoberta e as seis
recusas de parâmetros. Em `--timeout 3`, a CLI volta em 3,71 s com o runner
e seu grupo encerrados. A atualização incremental com `--spu2 pcsx2` retoma
após `SIGINT`. As chamadas VU1 interpretadas passam de uma para zero com
RAM, ciclos e cartão preservados. [C1000](evidence/macos-arm64-aligned-cli-c1000.json).

O C601 repete o gate com a CLI extraída do TAR.GZ C595 em Debian amd64
offline via Rosetta. Os quatro controles param em 1/5/8/8 quadros e
confirmam escalas 1×/1×/3×/8×. O timeout de 3 s observa o runner em
execução e confirma a saída do processo e do grupo. Cinco arquivos do
cache conservam SHA-256 e mtime. [C601](evidence/linux-x86-current-cli-c601.json).

No C606, a CLI C595 usa `build-gs auto --iso` nos dois GoWs. Omitir `--spu2`
seleciona `web-recomp` no recibo e no runner de cada jogo. `verify` passa
para ambos e os quatro boots pelo cache param no limite real de 600
quadros. [C606](evidence/linux-x86-current-retail-c606.json).
O TAR.GZ de `10aa92c` repete o bootstrap e a sequência
`build-gs auto --iso`, `verify --native-gs` e `run --native-gs` a partir
de um estado novo. A opção omitida mantém `web-recomp`, e os quatro boots
preservam os cartões e os arquivos dos dois perfis.
[C765](evidence/linux-x86-aligned-retail-c765.json).
Na instalação Linux `23fe790` preparada no C821, o C822 compila os dois
GoWs a partir de ISOs e verifica os perfis. O build usa
`--frames 1800 --rounds 3`. Os quatro boots headless usam `--frames 600`
e `--timeout 220` com `--scale 1` e `--scale 2`. Os oito grupos de
processos encerram, e os boots preservam os perfis de jogo.
O C839 repete as mesmas opções com o TAR.GZ `274537b`.
[C822](evidence/linux-x86-current-retail-c822.json) ·
[C839](evidence/linux-x86-aligned-retail-c839.json).

A prova de consumo Windows usa o mesmo driver nativo da CI com a CLI extraída.
Para os dois mixers, ela exige inspeções idênticas pelo ambiente e por
`--project` explícito, paradas reais em 1/5/8 quadros e escala padrão 1× e
explícitas 1×/2×/3× com `PS2_SCALE=8` no ambiente. Os controles recusam limites
inválidos antes de criar logs do runner ou iniciar a descoberta. Para
`--timeout 5`, o driver exige o registro de inicialização D3D12 enquanto a
CLI está em execução, erro de prazo antes do limite de quadros e Job Windows
sem processos ativos no retorno. O verificador liga esses resultados à CLI
extraída, ao mesmo adaptador WARP e ao cache registrado. Em `36ea06f`, o
quadro a 3× tem 5.898.242 ciclos, igual ao controle em 1×, e os cinco
arquivos do cache mantêm SHA-256 e mtime nos dois mixers.
[Driver da CI](../crates/launcher/examples/windows_iso_proof.rs) ·
[Pacote Windows](evidence/windows-x86-package-c4ed8b1.json) ·
[Prova Windows em 3×](evidence/windows-x86-cli-scale-36ea06f.json).

O C602 roda `cargo check --workspace --all-targets` para
`x86_64-pc-windows-msvc` com o Rust oficial 1.100.0 no Mac ARM64. A CLI e o
exemplo de consumo passam a análise do alvo Windows. O C984 omite `--spu2`
no ZIP `5e4574b` e registra `web-recomp` nos dois GoWs em D3D12/WARP.
[C602](evidence/windows-msvc-cross-check-c602.json) ·
[C984](evidence/windows-x86-aligned-retail-c984.json).

[Opções de execução](evidence/cli-options.json) · [Ciclo incremental](evidence/native-incremental.json) ·
[Testes CLI](../tests/test_cli.py) · [Staging](evidence/launch-staging.json) ·
[Fluxo ISO nativo](evidence/native-iso-build.json) ·
[Windows](evidence/windows-aot-host.json).
