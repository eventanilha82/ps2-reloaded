# Desempenho

**Português (Brasil)** · [English](en/performance.md)

## Execução aquecida

O jogo usa o executável C++ AOT já compilado. Um início normal não traduz
MIPS nem recompila VU. O launcher Rust confere a ISO, o ELF e o runner antes
de iniciar o processo; essa leitura integral pertence ao tempo de preparação.
`refresh-runtime` recompila apenas dependências invalidadas e refaz EE quando
a revisão do gerador muda. Saves ficam fora desse cache.

O bootstrap e `script/build_and_run.sh` usam o perfil Rust release por padrão.
O perfil de desenvolvimento continua nos checks; `--debug` no script abre
o build de desenvolvimento no LLDB. O caminho release conserva as mesmas
verificações SHA-256, receipts, arquitetura e supervisão.

Na medição inicial no Apple M4, `verify` caiu de aproximadamente 64 s para
4 s em cada título. É uma passagem pareada por jogo, com cache de arquivos
do sistema não controlado. Não mede compilação, FPS ou tempo até gameplay.
[Valores, comandos e limites](evidence/launcher-profile.json).

## Perfil do jogo

Meça o caminho final com UI, consumidor GS e áudio ativos. Captura de frames,
driver de áudio dummy, GS desligado e `PS2_TIME` mudam o trabalho ou o
agendamento; servem a diagnósticos separados. Registre cena, runner, escala,
backend, frame times, trabalho CPU/GPU/VU e falhas de áudio. FPS da janela
e ausência de estalos não demonstram equivalência de timing com o PS2.

## Resolução

Escala interna multiplica o raster do GS; tamanho de janela e HiDPI tratam
da apresentação. Registre os pixels efetivos, pois 4K de janela não prova
4K interno. Os trechos medidos de GoW I/II produzem scanout de 512×448 em 1×;
outros modos/cenas podem mudar esse tamanho. 2×/3× e o alvo 4K precisam de
validação em jogo, memória GPU e desempenho sustentado próprios.

[Renderização](rendering.md) · [Áudio/cadência](audio-timing.md) ·
[Plano M5–M7](master-plan.md).
