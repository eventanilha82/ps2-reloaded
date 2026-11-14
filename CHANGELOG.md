# Changelog

**Português (Brasil)** · [English](CHANGELOG.en.md)

## Unreleased

- **Integração:** CLI Rust com SDK fixado; GoW I e II na mesma base PS2 Web
  Recomp → wgpu → Metal, com builds AOT, receipts e saves separados.
- **Gráficos:** AA1 geral, composição dos dois circuitos PCRTC, sampler com
  precisão GS, recuperação de superfície e apresentação sincronizada.
- **Áudio e cadência:** mixer com intermediários largos, transporte PCM SPSC,
  prefill/drenagem, consumidor GS separado da UI e disponibilidade AppKit
  controlando novas aquisições de apresentação no macOS.
- **Input e persistência:** teclado completo, prioridade do gamepad,
  composição de scripts e commit completo de memory cards com retry.
- **Relógio CDVD:** conversão GMT+9 avança dia, mês e ano antes de codificar
  o calendário BCD, nas interfaces IOP e RPC.
- **Engenharia:** dependências fixadas, staging auditado, fixtures próprias,
  documentação técnica PT/EN e créditos/notices dos componentes utilizados.
  Oráculo EE de 52 casos compara 896 bytes com capturas do PCSX2 2.8.2;
  o gate nativo recusa resultado incompleto ou divergente.

Estado por jogo e limitações: [compatibilidade](docs/compatibility.md).
