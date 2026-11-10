# PS2 Reloaded

**Português (Brasil)** · [English](README.en.md)

Adaptador Rust para recompilar e executar jogos de PS2 com runtimes existentes.
Nome oficial: **PS2 Reloaded**; repositório e CLI: **ps2-reloaded**.
O “RE” também remete a engenharia reversa, além da referência a Matrix Reloaded.
O primeiro caminho implementado usa **PS2 Web Recomp nativo** e o núcleo do
**REA Launcher SDK**. Plataforma testada: macOS ARM64, Apple M4.

**Estado atual:** God of War II SCUS_974.81 concluiu dois encontros do Colosso
e chegou à entrada das vigas de Eastern Ramparts como código nativo ARM64,
com SDL2/wgpu/Metal no Apple M4. Saves no banho e no Palácio passaram em
boots novos pelo menu; o card persistente normal permanece preservado.
Após ampliar a cobertura VU apontada pelo profiler, o usuário confirmou
60 FPS e áudio aparentemente bom na primeira arena (antes: 20 FPS e som
picotado). Campanha, timing e os save points seguintes continuam pendentes.
GoW I também compilou em ARM64 e executou menu, cinematic e gameplay inicial
no navio pela mesma base PS2 Web Recomp → wgpu → Metal. M4 está fechado
no escopo de integração funcional inicial. Áudio, saves e campanha seguem na [homologação por jogo](docs/compatibility.md).

O launcher resolve a identificação da ISO/ELF, preparação de builds privados,
invocação do compilador/runtime, verificação de integridade, logs e caminhos
persistentes de saves. Nenhuma lógica de gameplay foi reconstruída.

## Preparar o ambiente

Requisitos já existentes no host: Git, Python 3.11+, Rust 1.95+ e Clang com
C++20 e `std::format` (Apple Command Line Tools). A fila nativa usa APIs
disponíveis a partir do macOS 14.4. O bootstrap instala
CMake/Ninja e compila SDL2 **dentro deste repositório**; não usa `brew install`,
não altera o Rust global e não instala Emscripten. CMake, Ninja e os
compiladores EE/VU locais recebem assinatura ad hoc para desenvolvimento:
o macOS desta sessão rejeitou assinaturas de ferramentas locais. Os backups
ficam em `.work/tool-signing/`.

```sh
./scripts/bootstrap.sh
./script/build_and_run.sh
```

O segundo comando compila a CLI e executa `doctor`. As revisões e o SHA-256
do wgpu-native estão em `third_party/pins.toml`; Cargo.lock fixa as dependências
Rust. O bootstrap atual contempla macOS ARM64. Linux e Windows ainda não
foram validados.

## Usar sua ISO

```sh
./scripts/cargo.sh run --locked -p ps2-reloaded -- inspect "/games/God of War II.iso"
./scripts/cargo.sh run --locked -p ps2-reloaded -- build "/games/God of War II.iso"
./scripts/cargo.sh run --locked -p ps2-reloaded -- verify gow2
./scripts/cargo.sh run --locked -p ps2-reloaded -- run gow2
```

Após compilar, os mesmos subcomandos estão em `target/debug/ps2-reloaded`.
Para GoW I, informe sua ISO no mesmo comando `build` e use `verify gow1`
e `run gow1`. Os títulos compartilham runtime, mantendo código gerado e saves
separados. O antigo `probe-runtime` da referência OpenGL foi retirado.
Execute na raiz do projeto ou informe `--project /caminho/do/projeto`.
`--state-dir` seleciona outro diretório privado, relativo ao projeto quando
o caminho não for absoluto. `PS2RECOMP_PROJECT` também seleciona o projeto.

`inspect` lê ISO9660 e ELF32 MIPS little endian, calcula SHA-256 da ISO e do
ELF e informa o BOOT2. O serial reconhece um **título candidato**; nenhuma
revisão comercial tem hash marcado como validado. Um título desconhecido
é identificado, mas seu build é recusado com o serial e hash para análise.
Não há patches de jogo ou hashes comerciais inventados.

`build` reutiliza a exploração upstream de chamadas indiretas, módulos,
overlays e microprogramas VU. Ambos os títulos usam 12.000 frames por rodada, definidos
no manifest, e oito rodadas máximas; `--frames` permite outro limite.
Não são mudanças no relógio do jogo. Uma execução de
exploração ainda pode parar por código ausente: o receipt registra o motivo,
e build concluído significa somente **compilado**. Os logs preservam as
falhas para investigação.

Para uma execução limitada, sem janela:

```sh
target/debug/ps2-reloaded run gow2 --headless --frames 600 --timeout 120
```

`run` confere hashes/arquitetura antes de iniciar, aguarda o processo e
reporta código não traduzido ou outra parada anormal mesmo quando o runner
retorna zero. Ctrl+C e timeout encerram o grupo de processos criado pelo
adaptador. `verify` verifica integridade; não certifica gameplay ou timing.

Teclado do runner: setas movem; **A** = Quadrado, **S** = Triângulo,
**Z** = Cruz, **X** = Círculo; **Q/W** = L1/R1, **1/2** = L2/R2,
**Enter** = Start, **Backspace** = Select e **F11** = fullscreen.
**I/J/K/L** = analógico direito (cima/esquerda/baixo/direita), **U/O** = L3/R3.
Valores do controle testados na interface SIO2; controle físico e fullscreen
ainda não testados. Detalhes em [docs/input.md](docs/input.md).

Novas cenas podem usar programas VU ainda interpretados. Para investigação,
`PS2_VU_RECORD=/caminho/privado/vu1` registra misses pelo recurso upstream;
`ps2-reloaded compile-vu gow2 /caminho/privado/vu1` recompila apenas essa
cobertura no build existente, relinka e atualiza o hash do receipt. O binário
anterior é preservado se a etapa falhar. Não publique essas capturas ou o
código gerado. Captura de imagens com `--frames-dir` no runner desativa os
workers upstream e não representa o desempenho normal da janela.

Para atualizar apenas o runtime, reaproveitando a tradução EE/VU existente:

```sh
target/debug/ps2-reloaded refresh-runtime gow2
```

O comando aplica as adaptações auditadas no staging, recompila as dependências
alteradas, relinka e atualiza o receipt, com restauração do executável anterior
em caso de falha. `run` continua carregando o binário pronto. A correção dos
contornos do tutorial em 1× está descrita em [docs/gs-aa1.md](docs/gs-aa1.md).
A precisão da amostragem das texturas tem [referência independente em 1×](docs/gs-texture-filter.md).
A adaptação AA1 cobre
linhas e triângulos com textura, Gouraud e fog, validada com geometria de
referência independente. Pesquisa das 28 referências, overflow do mixer e
transporte SDL com rampas transitórias em
[docs/aa1-audio-research.md](docs/aa1-audio-research.md).
A notificação da fila no macOS foi corrigida usando esperas e despertares
no mesmo endereço; o áudio das cinematics continua sob avaliação em
[docs/gs-queue.md](docs/gs-queue.md).
No macOS, a UI SDL e o consumidor GS/Metal agora usam threads separadas;
falhas transitórias de aquisição não reconfiguram a superfície. Testes de
minimizar/restaurar reduziram as faltas de áudio no trecho comparado.
Método e limites em [docs/native-cadence.md](docs/native-cadence.md).

## Arquivos e saves

- ISO: sempre lida, nunca alterada. O pipeline cria uma referência para ela.
- Builds, ELF extraído e C++ derivado: `.work/ps2recomp/builds/`, ignorados pelo Git.
- Receipt do último build concluído: `.work/ps2recomp/games/<id>/build.json`.
- Memory card: `.work/ps2recomp/saves/<id>/<SHA-256-do-ELF>/card.ps2`.
- Logs: `.work/ps2recomp/launcher.log` e `.work/ps2recomp/logs/`.

Um novo build não substitui o diretório de saves. Faça backup dele antes de
remover `.work`. Saves de revisões distintas ficam separados pelo hash do
ELF. A persistência do caminho foi testada; salvar/carregar no jogo depende
da validação real de cada revisão. Para remover o ambiente local, preserve
os saves e depois remova somente os diretórios de build/cache que desejar.

## Verificar o projeto

Guias: [documentação em português](docs/README.md),
[English documentation](docs/en/README.md) e [contribuição](CONTRIBUTING.md).
O fluxo usa commits por tema, branches `codex/...` e revisão por pull request.

```sh
./scripts/check.sh
./scripts/check.sh --native
```

O primeiro executa formatação, testes Rust, Clippy e testes da CLI. O segundo
acrescenta as regressões upstream e o pipeline completo com ISO **sintética**
em um caminho com espaços, acentos e apóstrofo. Nenhum teste usa dados de jogo.

O teste nativo verifica branch delay slot, branch-likely, valores de 64 bits,
FPU, LQ/SQ de 128 bits, não retorno de `Exit`, integridade da ISO, recusa de
binário alterado e preservação do caminho de saves. Também verifica quinze
casos de cobertura AA1, 1.600 geometrias independentes, 28.800 desenhos CPU,
dezoito de fila, dezoito de teclado/gamepad, vinte de scripts até SIO2 e mixer/transporte de
áudio. Para exigir também 1.800 desenhos na GPU, execute
`python3 scripts/native_smoke.py --gpu`. Os dez testes VU upstream
também comparam saídas nativas e Wasm. A estratégia PCSX2 está em
`docs/differential-testing.md`; o replay completo em PCSX2 ainda não foi feito.
A referência AA1 separada compila funções SW PCSX2 inalteradas e produz apenas
fatos sintéticos; não há linkagem de código PCSX2 no produto.
O teste integrado também cobre estatísticas ordenadas no GS, passagem
concorrente de resize/progresso, objetos temporários macOS e, com `--gpu`,
quinze casos de recuperação de superfície com trabalho Metal real.
Oito casos adicionais exercitam persistência do card pelo SIO2 real, incluindo
escrita parcial, retry e fechamento. Método e limites em
[memory cards](docs/memory-cards.md); o ciclo de save point real é separado.
O experimento de apresentação suave foi retirado; o refresh restaura o blit
original também em stages antigos. A composição dos dois circuitos PCRTC
tem 31 casos explícitos em CPU e 547 CPU/Metal em cada escala 1×/2×/3×,
incluindo referência do blender fixo da GPU. O sampler compara 4.096 valores
RGBA UV/STQ com capturas do PCSX2 já instalado, em CPU e, com Metal, nas
três escalas. Pontos e interiores AA1 exercitam ambos os samplers.
Não há instalação de outro PCSX2 ou linkagem dele ao produto.
Método e limites: [composição GS](docs/gs-pcrtc.md),
[precisão das texturas](docs/gs-texture-filter.md) e
[histórico de apresentação](docs/font-presentation.md).

## Limitações e evidências

[Checklist do plano mestre](docs/master-plan.md): marcos entregues, parciais e pendentes.

`docs/progress.md` registra o que foi implementado, compilado, testado e
executado. `docs/compatibility.md` separa os onze critérios de GoW II.
`docs/research.md` contém decisões, limites das demonstrações upstream e
licenças. O inventário completo e logs estão em `docs/evidence/`.

A primeira arena apresentou personagens, HUD, ataques e efeitos. Isso não
certifica fidelidade gráfica nem compatibilidade completa. O perfil inicial
apontou o worker VU no interpretador. A cobertura ampliada tem 590 entradas
VU nativas; o mesmo trecho de 1.800 frames passou de 89,34 s para 32,49 s,
incluindo startup. O usuário observou 60 FPS na janela e áudio aparentemente
bom. Condições e limites em `docs/evidence/gow2-performance-{before,after}.json`.
Em 300 frames separados, pelo menos 152.100 amostras VU não divergiram do
interpretador upstream. Não houve comparação de VU com PCSX2 ou validação de
campanha nesta sessão.

Não distribuímos ISO, BIOS, ELF, C++ recompilado de jogos ou assets. Use os
arquivos originais que você possui. Nada é publicado automaticamente.

## Créditos e contribuições

Construído sobre [REA Launcher SDK](https://github.com/akitaonrails/rea-launcher-sdk)
de Akita e [PS2 Web Recomp](https://github.com/snuri00/ps2-web-recomp) de Samir
Nuri. A pesquisa de GoW I usa os trabalhos de
[KIexster](https://github.com/KIexster/god-of-war-recomp),
[Waffle565](https://github.com/Waffle565/God-Of-War-Native-Port) e
[PS2Recomp](https://github.com/ran-j/PS2Recomp). Créditos e licenças em
`THIRD_PARTY.md`.

Problemas no adaptador/manifests pertencem a este projeto. Bugs do núcleo
compartilhado do launcher devem ser reportados ao SDK. Os rascunhos das
correções locais estão em `docs/CONTRIBUTIONS.md`; não foram publicados.

## Desenvolvimento

[Mapa do código e manutenção](docs/development.md) ·
[Plano mestre e próximos marcos](docs/master-plan.md).
A apresentação C18 usa Mailbox anunciado ou FIFO; o usuário confirmou o fim
da linha horizontal na cinematic de GoW I. [Validação e limites](docs/gs-vsync.md).
