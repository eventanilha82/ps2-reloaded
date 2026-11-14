# Persistência de memory cards

**Português (Brasil)** · [English](en/memory-cards.md)

Cards pertencem ao usuário e ficam fora dos builds, indexados por título e
SHA-256 do ELF em `.work/ps2recomp/saves/`. Build, refresh e VU incremental
preservam esses arquivos.

## Contrato de commit

A adaptação C12 conserva comandos SIO2 e os dados produzidos pelo jogo.
O host cria exclusivamente um arquivo temporário ao lado do destino e só
faz rename após escrita completa, flush, sincronização POSIX e fechamento.
Uma falha preserva o arquivo anterior e mantém dirty pendente para retry.
O callback de sucesso ocorre após o commit. Encerramento normal força dados
pendentes; falha retorna código não zero e `memory card write failed`.

O formato aceito é raw: 16.384 páginas × 528 bytes = **8.650.752 bytes**.
Arquivos de outro tamanho ou leitura incompleta são recusados como graváveis.
Um caminho novo representa card não formatado; o próprio jogo formata/salva.
Não há conversão automática de formato.

Implementação: `ps2-web-recomp-card-io.toml`,
`ps2-web-recomp-card-shutdown.toml` e a fronteira de arquivos do runtime.
A troca completa segue o contrato de persistência do SDK reutilizado.

## Calendário do CDVD

O jogo obtém o calendário pelo runtime e grava seus próprios metadados.
C21 converte o instante UTC inteiro para GMT+9 antes de formar os bytes BCD,
tanto em `cdvdman` quanto no RPC `CDVDFSV`. Assim, a meia-noite avança também
dia, mês e ano, incluindo anos bissextos. Formato e status retornados são
preservados; arquivos existentes não são reescritos pela correção.

A base de tempo interna segue a [referência CDVD do PCSX2](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/CDVD/CDVD.cpp).
Configuração de fuso/OSD e horário exibido pelo jogo são outra camada.
O teste [cdvd_clock.cpp](../tests/cdvd_clock.cpp) executa os dois callbacks
reais com relógio de teste fixo: BCD, status, limites de escrita e viradas
de calendário. [Resultados e limites](evidence/cdvd-clock.json).

## Validação e limites

`tests/memory_card.cpp` exercita SIO2/filesystem reais: debounce, reabertura,
retry, escrita parcial, hard link, shutdown e recusa de arquivo truncado.
Fixtures e diretórios são sintéticos; nenhum card normal entra nos testes.

GoW II tem ciclos reais salvar/fechar/carregar pelo menu no banho e no
Palácio. Sobrescrita/dois slots e interoperabilidade foram avaliados em
cópias isoladas; a cobertura não se estende automaticamente a outros pontos.
GoW I cobre formatação/save/sobrescrita no slot lógico 1 em Shipwrecked
Vessel. O PCSX2 2.8.2 carregou esse save e gravou um slot lógico 2 vazio;
processos nativos novos carregaram ambos pelo menu original, sem snapshots.
A data exibida difere entre ambientes; configuração de fuso/OSD e causa ainda
não foram alinhadas. Outros pontos e escrita nativa em outros slots seguem abertos.

Comparações raw devem registrar o momento do hash e mudanças próprias de
cada ferramenta, preservando o arquivo integral. Não normalizar bytes para
forçar igualdade. Perda de energia, encerramento forçado durante gravação,
outros formatos e Windows permanecem fora da validação atual.

[Evidência de armazenamento](evidence/memory-card-validation.json) ·
[Saves GoW I](evidence/gow1-save-cycle.json) ·
[Interoperabilidade GoW I](evidence/gow1-save-interop.json) ·
[Saves GoW II](evidence/gow2-save-cycle.json) · [Compatibilidade](compatibility.md).
