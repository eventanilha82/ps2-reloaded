# Componente SPU2 candidato

**Português (Brasil)** · [English](README.en.md)

Reutiliza mixer, ADSR, interpolação, reverb, registradores, DMA e Freeze/Thaw
do PCSX2 fixado. As unidades originais são incluídas/compiladas sem alterar
seus cálculos; source.json confere os arquivos usados. A ponte fornece
RAM e registradores vivos do IOP existente, IRQ, agendamento e PCM para o
sink SDL existente.

System.cpp acrescenta ao snapshot os blocos decodificados referenciados
pelas vozes, sua relação com o cache, IRQs pendentes e PCM ainda não enviado.
Endereços do host não são persistidos. O formato próprio 2 é experimental;
não é um estado completo de jogo nem substitui o formato do runner.

Os targets explícitos ps2_reloaded_spu2_routing_checks,
ps2_reloaded_spu2_state_checks e ps2_reloaded_iop_dma_irq_checks usam dados
próprios e o runtime real, sem executar uma CPU guest ou abrir janela/áudio
físico. O subdiretório fica fora
do build padrão. O mixer padrão continua anterior; build-gs --spu2 pcsx2
ativa a candidata explicitamente em GS/Metal, com snapshot próprio v13.
Adoção como padrão continua pendente.

A primeira candidata recusa transferências que cruzam o fim da RAM IOP
contígua; o mapeamento espelhado ainda precisa de implementação/qualificação.
Cancelamento, demais formatos MMIO/DMA e domínios DSP exigem cobertura maior.
Adoção pelos jogos requer identidade de backend/estado, build empacotado,
compatibilidade, escuta, AV sync e desempenho próprios.

Uso e limites: [áudio](../../docs/audio-timing.md).
Licença: [GPL-3.0-or-later](../gs_wgpu/COPYING.GPLv3), com crédito ao PCSX2
Dev Team. O componente busca fonte no archive fixado já usado pelo GS;
não contém jogo, BIOS ou outro dado comercial.

O target de IRQ verifica leituras/escritas DICR e conclusões mascaradas com
ack/habilitação posterior contra o controlador original fixado. A fixture
compara streams completos; não recria um modelo de resultado.

A finalização do produtor entrega o lote PCM parcial antes do EOF do host,
sem executar novos ciclos nem mudar ganho/DSP. O target explícito
ps2_reloaded_spu2_eof_checks exercita todos os resíduos de 32, inclusive vazio,
WAV e drenagem no transporte real; o gate confere PCM com a referência original.
