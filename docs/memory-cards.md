# Persistência de memory cards

**Português (Brasil)** · [English](en/memory-cards.md)

O launcher mantém os cards fora dos builds, por título e SHA-256 do ELF.
Atualizar runtime ou recompilar VU não recria esses arquivos. A validação
de armazenamento abaixo usa somente dados sintéticos próprios e diretórios
privados; o ciclo de save point do jogo é registrado separadamente.

## Falhas reproduzidas na base

O runtime limpava `dirty` antes de escrever e abria o destino com truncamento.
Também não forçava o commit no encerramento. Testes no protocolo SIO2 real
reproduziram:

- Falha temporária de acesso: a atualização deixava de ser tentada.
- Escrita parcial com limite de arquivo do próprio processo: o card anterior
  era truncado para 4.096 bytes.
- Card com hard link: a gravação alterava também o arquivo original ligado.
- Fechamento antes dos cinquenta ticks de debounce: os últimos dados não chegavam ao disco.
- Falha ao persistir no fechamento: o processo ainda reportava parada normal.
- Arquivo truncado: era aceito como se fosse um card utilizável.

## Correção geral C12

A adaptação conserva os comandos de card e os dados produzidos pelo jogo.
Somente o carregamento/commit no host é ajustado. O contrato de troca de
arquivo segue o [fsx do SDK fixado](https://github.com/akitaonrails/rea-launcher-sdk/blob/ff00ab96b04789c6b92a2a54c75ad58315da1f2c/crates/rea-launcher/src/fsx.rs).
O runtime C++ usa um helper estreito para essa fronteira de filesystem.

O arquivo novo é criado exclusivamente ao lado do destino. Escrita, flush,
sincronização POSIX e fechamento precisam terminar antes do rename. Falhas
preservam o destino e mantêm a atualização pendente para outra tentativa.
O callback de sucesso só ocorre depois do commit. No encerramento normal,
o runtime tenta gravar os dados pendentes; uma falha produz código não zero
e motivo final `memory card write failed`.

O formato aceito é raw de 16.384 páginas de 528 bytes, **8.650.752 bytes**.
Arquivo existente de tamanho diferente ou leitura incompleta não é exposto
como card gravável. Não há conversão automática de outros formatos.
Um caminho inexistente continua representando um card novo, não formatado;
a formatação e o save são feitos pelo próprio jogo.

Patches com preimages exatos: `ps2-web-recomp-card-io.toml` e
`ps2-web-recomp-card-shutdown.toml`. Checkouts upstream permanecem originais;
o bridge aplica as adaptações nos três caminhos: build, refresh e VU incremental.

## Validação e limites

`tests/memory_card.cpp` exercita SIO2 e filesystem reais: debounce, gravação,
reabertura em processo novo, retry, escrita parcial, hard link, encerramento,
erro no encerramento e recusa de arquivo truncado, agrupados em oito casos.
Seis casos de regressão falham na base e passam no candidato; escrita/leitura
normais passam nos dois. O limite de arquivo e SIGXFSZ são alterados somente
no processo descartável de teste. Nenhum card do usuário é usado.
Resultados: [memory-card-validation.json](evidence/memory-card-validation.json).

O pipeline integrado com Metal passou, incluindo os oito casos e refresh/VU
incremental. O runner local atualizado é
`0043705b1faacbfa422b9f45fe78e545cb7b3256d93d8a7ea7a9a1f12a785ba4`.
Tamanho/mtime dos 157 C++ e 157 objetos do jogo foram preservados.
Os saves persistentes permaneciam vazios e inalterados nessa atualização.

Isso valida a camada de armazenamento em macOS ARM64. Não certifica outros
formatos, Windows, perda de energia, encerramento forçado durante um save ou
integridade semântica completa do filesystem do jogo.

Em 9/11, o próprio GoW II formatou e gravou o primeiro save point no runner
C17. Um processo novo, sem restaurar snapshot, abriu Load e retomou Rhodes
Bathhouse; o hash do card permaneceu igual. Esse primeiro ciclo real passou.
Sobrescrita do slot 1 e novo carregamento pelo menu também passaram numa
cópia isolada; o card normal ficou intacto. A cópia nativa também carregou
no PCSX2 v2.8.2 existente. O jogo gravou ali o segundo slot; processos nativos
novos carregaram esse slot e recarregaram o primeiro. Dois slots lógicos do
mesmo ponto passaram na ida/volta, sem substituir o card normal. Outros pontos,
mais slots e a semântica completa do filesystem continuam pendentes.
[Método e evidência](gow2-m3.md).

Ao comparar arquivos com a referência, registrar também quando o hash foi
medido. O PCSX2 v2.8.2 armazena seu checksum de 64 bits em `0x210` ao fechar
um card PS2, conforme o [fonte da versão instalada](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/SIO/Memcard/MemoryCardFile.cpp#L353).
Na cópia de teste, após os encerramentos, somente esses oito bytes diferiram
da cópia feita durante a sessão; os demais bytes ficaram iguais. O hash raw
mudou e isso deve ser registrado, sem mascarar ou reescrever o arquivo para
obter igualdade. O card persistente normal permanece separado.

O arquivo completo após o encerramento, sem normalização, também carregou
o slot 2 em um processo nativo novo pelo menu. O gameplay retomou e a captura
final coincidiu byte a byte com o carregamento da cópia anterior. O hash raw
permaneceu igual após a leitura nativa. Isso cobre esse slot/ponto e essa
revisão, não formatos arbitrários ou toda a campanha.

O segundo save point, Rhodes Palace, também passou em 9/11: o jogo gravou
o slot 2 vazio de uma cópia privada e mostrou Save Complete. Um boot novo
carregou Palace / Normal / 0:23:25; outro retomou o primeiro slot do banho,
0:09:59. O hash da cópia permaneceu igual nos dois carregamentos e o card
normal continuou intacto. A interoperabilidade PCSX2 acima ainda cobre apenas
o banho; a referência não carregou o novo save do Palácio nesta rodada.
[Resultados e limites](gow2-m3.md).
