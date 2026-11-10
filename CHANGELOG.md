# Changelog

**Português (Brasil)** · [English](CHANGELOG.en.md)

## Unreleased

- M4 concluído no escopo original de integração funcional: GoW I ARM64, menu, cinematic e gameplay inicial na base comum. Homologação completa por jogo permanece na matriz; próximos marcos M5–M7 estão no plano mestre.
- C18: apresentação sincronizada no runtime existente, Mailbox anunciado ou FIFO. Corrige o tearing confirmado na queda de Kratos; seis regressões de seleção, quinze de aquisição e comparação de imagem/ciclos passaram. Usuário confirmou que a linha sumiu.
- Manutenção: branches antigas preservadas em bundle verificado, PR substituído fechado e limpeza recuperável de artefatos dispensáveis. Guia PT/EN de desenvolvimento organiza responsabilidades, cache, revisão e ciclo de Git.

- GoW I passa a usar PS2 Web Recomp → wgpu → Metal, a mesma base de GoW II. Manifest experimental, build ARM64, menu, cinematic e gameplay inicial Metal; código recompilado e saves próprios. O probe PS2Recomp/KIexster foi retirado da CLI e dos pins de build; evidências históricas preservadas.
- GoW II avançou pelo puzzle do Palácio, elevador e cinematic até a entrada das vigas de Eastern Ramparts. Controle contínuo de 35.421 frames reproduziu ciclos e imagem da rota assistida, com card intacto; replay longo executado no PCSX2 instalado, sem equivalência numérica de timing.
- CI baixa o mesmo Gitleaks 8.30.1 fixado pelo SDK pela API oficial, com conferência de versão/SHA-256; corrige HTTP 504 repetido no link de release, mantendo a varredura completa obrigatória.

- Entrada por scripts compõe direções do analógico esquerdo e eixos explícitos, liberando o controle ao fim dos eventos. Vinte verificações de parser/input/SIO2; treze divergências reproduzidas na base.
- Sampler GS com pesos de quatro bits e truncamento por eixo em CPU/Metal. Referência independente de 4.096 amostras RGBA, UV/STQ; comparação pós-composição do tutorial em 1×, mantendo atlas e lógica originais.
- Composição geral dos dois circuitos PCRTC em CPU/Metal, com PMODE, formatos, offsets, magnificação e BGCOLOR capturado. 31 casos CPU e 547 CPU/Metal em cada escala 1×/2×/3×; refresh e recaptura do tutorial em 1× concluídos, preservando os 157 pares EE/VU.
- Gamepad conectado tem prioridade no gameplay da porta 1; desconectar restaura o teclado. Dezoito casos SIO2, com falha de prioridade reproduzida na base; controle físico substituto ainda pendente.
- Experimento de apresentação suave C13 retirado por decisão do usuário. Staging restaura o blit original também em builds antigos; regressão e suíte sintética completa Metal passaram.
- Memory cards com troca de arquivo completo, retry após falha, recusa de arquivo truncado e commit no encerramento; oito casos SIO2/filesystem, seis regressões reproduzidas na base. Primeiro ciclo real GoW II salvar/fechar/carregar pelo menu, sobrescrita e dois slots com interoperabilidade nativa↔PCSX2 passaram em 9/11. Mais pontos/slots pendentes.
- Histórico inicial por tema, documentação PT/EN, snapshots da CLI e checks de repositório/CI.

- Nome oficial PS2 Reloaded; pacote e CLI passam a se chamar `ps2-reloaded`.
- CLI nativa Rust sobre REA Launcher SDK fixado, com inspect/build/run/verify/doctor.
- Manifests experimentais de GoW I/II usam a mesma base, com compatibilidade registrada por jogo.
- Pipeline PS2 Web Recomp nativo, staging privado, receipts, logs e saves separados.
- Adaptações locais de Bash 3.2, CMake shader quoting e syscall Exit.
- Regressões upstream, CLI e teste integrado ARM64 sem dados comerciais.
- Auditoria com commits/licenças, evidências e critérios de compatibilidade separados.
- GoW II SCUS_974.81 executado no Apple M4 até combate; usuário confirmou 60 FPS e áudio aparentemente bom após ampliar a cobertura VU.
- Comando compile-vu para capturas upstream, relinkagem e atualização transacional do receipt; GoW II usa 12.000 frames de exploração por padrão.
- Cópias novas assinadas para ferramentas e lançamentos macOS; artefatos e saves preservados.
- Auditoria dos seis links suplementares; 152.100 amostras VU sem divergência frente ao interpretador no trecho testado.
- AA1 geral no GS para linhas/triângulos, incluindo textura/Gouraud/fog, substituindo o protótipo restrito do tutorial. Referência independente: 1.600 geometrias, 53.869 fragmentos e 28.800 desenhos CPU/Metal; fontes e fidelidade GS completa continuam em avaliação.
- Comando refresh-runtime para relinkar atualizações do host reaproveitando EE/VU, com verificação de integridade, backup e preservação dos saves.
- Pipeline AA1 separado; ambos os shaders recebem conservação de atributos constantes e pesos corretos de fog.
- Correção da notificação da fila no macOS usando APIs públicas de espera/despertar por endereço, com dezoito casos sintéticos; estalos das cinematics ainda sob avaliação.
- Teclado completo com analógico direito em I/J/K/L e L3/R3 em U/O, com dezesseis casos de teclado/gamepad conferidos nos bytes SIO2.
- SPU2 com intermediários int64 antes da saturação, após reproduzir inversão de sinal no mix de 24 vozes; seis casos com sanitizer.
- Transporte SDL com ring SPSC, prefill de 64 ms, backpressure, rampas transitórias de 2,67 ms e drenagem/estatísticas; PCM estável preservado. Testes concorrentes, ThreadSanitizer e callback SDL dummy.
- Pesquisa atualizada das 28 referências registradas, incluindo comparação do SDK Akita v0.4.3; pin do build preservado.
- Aquisição Timeout/Occluded mantém a superfície válida; regressão com quinze casos e trabalho Metal real pendente.
- Consumidor GS/Metal separado da UI SDL no macOS, resize/progresso atômicos, estatísticas ordenadas na fila existente e pools locais de objetos temporários. Duas comparações de minimizar/restaurar: zero faltas de áudio no worker, duas em cada controle com GS na UI.

