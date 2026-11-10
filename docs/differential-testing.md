# Comparação diferencial

**Português (Brasil)** · [English](en/differential-testing.md)

O objetivo é comparar estados equivalentes, não contagens de testes. A fixture
em `tests/synthetic.py` é código original do projeto e pode ser carregada em
um console de referência ou PCSX2 sem redistribuir um jogo comercial.

## Primeiro checkpoint

O ELF entra em `0x00100000`. Antes de `Exit`, escreve os resultados abaixo em
RAM little endian. O modo nativo imprime os words com `PS2_PEEK=102000,40`.

| Endereço EE | Words esperados (hex) | Contrato |
|---|---|---|
| 00102000 | 0000000C | BEQ tomado executa o delay slot uma vez |
| 00102008 | 00000000 FFFFFFFF | DADDIU/DSLL32/SD preservam 64 bits |
| 00102010 | 40400000 | ADD.S: 1 + 2 = 3 |
| 00102014 | 00000000 | BNEL não tomado anula o delay slot |
| 00102018 | 00000000 | O store após Exit não é executado |
| 00102030 | 01234567 89ABCDEF 13579BDF 2468ACE0 | LQ/SQ mantêm os 128 bits |

Na referência, pausar antes da syscall para capturar GPR/FPR/HI/LO e esses
endereços; depois verificar separadamente que Exit não retorna. O runtime
marca o PC com um bit interno de unwind: esse bit não é um registrador
arquitetural comparável. Ciclos do host, tempo de inicialização e frame
counter inicial também não são comparações diretas de timing.

## Próximos casos

Expandir somente após uma divergência ou necessidade concreta: saltos entre
unidades de 16 KiB e chamadas indiretas; overflow/sign extension; alinhamento,
LWL/LWR/LDL/LDR; operações MMI com saturação; bit patterns FPU para underflow,
overflow, divisão e rounding; VU flags/Q/CLIP e sincronização DMA/VIF; IOP
interrupts e acesso à memory card. Os dez casos VU existentes são reutilizados.

Para cada fixture guardar fonte, hash do ELF, versão/commit de cada runner,
checkpoint, estado inicial, input por frame, saída observada e divergência.
A referência deve vir de execução identificada: não escrever um JSON esperado
e rotulá-lo como saída PCSX2. Nesta sessão só existem expectativas próprias e
saída do runner nativo; a etapa diferencial PCSX2 está **pendente**.

Com a ISO de GoW II, começar por boot → menu → mesma dificuldade → mesma cena,
com entradas programadas por frame. Fixar a revisão por SHA-256, a região e
o save inicial. Comparar estados de gameplay antes de imagem/áudio. Para
timing, registrar clock/eventos EE, VU, DMA e vblank; para física/IA usar
checkpoint e inputs equivalentes. Registrar saves separadamente de quick
states, que são específicos do runtime. Campanha exige um percurso completo,
não apenas uma captura de combate.

## Comparação VU executada nesta sessão

Com a cobertura AOT ampliada, o recurso existente `PS2_VU_CHECK=1` executou
300 frames a partir do snapshot privado da primeira arena (frame 12.000).
Ele compara cada 64ª chamada compilada com o interpretador upstream a
partir dos mesmos registradores e memória VU. O último resumo periódico
registrou 152.100 chamadas amostradas e zero divergências. O processo
terminou no frame 12.300 pelo limite solicitado. O total pode exceder o
último múltiplo de 100 reportado pelo runtime.

Isso testa AOT contra o interpretador do mesmo runtime, que pode compartilhar
erros de hardware. Não prova o restante das cenas nem substitui PCSX2/PS2.
Resultado e escopo em `evidence/gow2-vu-check.json`. Capturas/memória e código
derivado ficam em `.work/`. As fontes suplementares fornecem ferramentas
de replay e comparação, documentadas em `additional-upstreams.md`.

## Primeiro replay real de input na referência — 9/11

O PCSX2 v2.8.2 já instalado aceitou uma gravação própria de input no seu
formato 1, extensão `.p2m2`, com 361 frames declarados. Os comandos relativos
equivalem à rodada nativa de travessia do banho de Rhodes: esquerda por
75 frames, salto, R1 e salto para soltar o gancho. Em ambos os runtimes,
Kratos alcançou a plataforma oposta. A referência pausou ao fim do replay
e depois encerrou normalmente pela interface, exit 0.

O ponto de jogo é o mesmo, mas os snapshots são próprios de cada runtime e
não foram alinhados numericamente. A captura final da referência precisou
de um VSYNC retomado após o fim do replay; o arquivo de input, que então
entrou em modo de gravação, foi arquivado antes de restaurar o original.
Não comparar essa imagem como se fosse o mesmo frame da captura nativa.
O resultado verifica qualitativamente essa sequência e destino, sem provar
timing, estados EE/FPU/memória, física completa ou fidelidade visual.
Cards, gravações, snapshots e imagens permanecem privados. Metadados:
[gow2-save-cycle.json](evidence/gow2-save-cycle.json), campo
`reference_interoperability.traversal_replay`.

## Replay maior na referência instalada — 10/11

O PCSX2 v2.8.2 processou os 27.451 frames declarados. O log confirmou pausa
automática final e troca para gravação; capturas durante a execução mostraram
gameplay. Faltou captura final e alinhamento numérico dos estados iniciais.
A sessão terminou pelo prazo de 900,49 s do supervisor, exit 0. O arquivo
ganhou um registro de 36 bytes após o cabeçalho/prefixo original intacto.
Isso amplia o exercício do caminho de replay, sem aprovar timing, física
completa ou igualdade de destino. [Metadados](evidence/gow2-save-cycle.json),
campo `extended_reference_replay`.
