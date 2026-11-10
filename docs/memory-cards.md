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

## Validação e limites

`tests/memory_card.cpp` exercita SIO2/filesystem reais: debounce, reabertura,
retry, escrita parcial, hard link, shutdown e recusa de arquivo truncado.
Fixtures e diretórios são sintéticos; nenhum card normal entra nos testes.

GoW II tem ciclos reais salvar/fechar/carregar pelo menu no banho e no
Palácio. Sobrescrita/dois slots e interoperabilidade foram avaliados em
cópias isoladas; a cobertura não se estende automaticamente a outros pontos.
GoW I ainda precisa de seu próprio ciclo real.

Comparações raw devem registrar o momento do hash e mudanças próprias de
cada ferramenta, preservando o arquivo integral. Não normalizar bytes para
forçar igualdade. Perda de energia, encerramento forçado durante gravação,
outros formatos e Windows permanecem fora da validação atual.

[Evidência de armazenamento](evidence/memory-card-validation.json) ·
[Evidência do jogo](evidence/gow2-save-cycle.json) · [Compatibilidade](compatibility.md).
