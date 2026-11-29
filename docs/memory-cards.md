# Persistência de memory cards

**Português (Brasil)** · [English](en/memory-cards.md)

Cards pertencem ao usuário e ficam fora dos builds, indexados por título e
SHA-256 do ELF em `.work/ps2recomp/saves/`. Build, refresh e VU incremental
preservam esses arquivos.

## Contrato de commit

A adaptação C12 conserva comandos SIO2 e os dados produzidos pelo jogo.
O host cria exclusivamente um arquivo temporário ao lado do destino e só
substitui o destino após escrita completa, flush, sincronização e fechamento.
POSIX conserva `fsync`/`rename`. Windows usa caminhos UTF-16, `_commit` e
`std::filesystem::rename`, que na STL MSVC substitui o arquivo existente sem
apagá-lo antes. O temporário permanece no mesmo diretório. Isso não qualifica
resistência a perda de energia. Uma falha preserva o arquivo anterior e mantém
dirty pendente para retry.
O callback de sucesso ocorre após o commit. Encerramento normal força dados
pendentes; falha retorna código não zero e `memory card write failed`.

O formato aceito é raw: 16.384 páginas × 528 bytes = **8.650.752 bytes**.
Arquivos de outro tamanho ou leitura incompleta são recusados como graváveis.
Um caminho novo representa card não formatado; o próprio jogo formata/salva.
Não há conversão automática de formato.

Implementação: `ps2-web-recomp-card-io.toml`,
`ps2-web-recomp-system.toml` e a fronteira de arquivos do runtime.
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

A exibição local usa os parâmetros OSD do console. O padrão nativo anuncia
OSD legado (versão 0), interpretado como GMT+9; o perfil da referência usa
versão 1 e deslocamento zero. Um controle isolado de GoW I muda apenas a
versão OSD e reproduz a diferença de nove horas com o mesmo card intacto.
Os dois valores foram consultados por uma
[fixture própria](../tests/osd_config_fixture.py); a conversão observada segue
a [semântica PS2SDK](https://github.com/ps2dev/ps2sdk/blob/master/ee/kernel/src/osd_config.c).
O controle diagnóstico não foi promovido: o produto mantém seu padrão,
e perfil regional/API OSD moderna completa exigem implementação própria.
[Configurações, capturas e limites](evidence/osd-calendar.json).

## Validação e limites

`tests/memory_card.cpp` exercita SIO2/filesystem reais: debounce, reabertura,
retry, escrita parcial, hard link, shutdown e recusa de arquivo truncado.
A mesma fixture verifica primeira gravação sem arquivo anterior e todos os
bytes fora do payload. O alvo explícito `ps2_reloaded_card_checks` reutiliza
o runtime/AOT selecionado; não participa do build normal. No Windows, inclui
recusa da substituição por um handle sem `FILE_SHARE_DELETE`, preservação
integral, remoção do temporário e retry após liberar o handle. O limite de
escrita parcial POSIX continua separado. A CI exige execução nativa antes de
qualificar o armazenamento Windows. Fixtures e diretórios são sintéticos;
nenhum card normal entra nos testes.

GoW II tem ciclos reais salvar/fechar/carregar pelo menu no banho e no
Palácio. Sobrescrita/dois slots e interoperabilidade foram avaliados em
cópias isoladas. O candidato GS/Metal gravou Return from Hades no slot 4
vazio e carregou esse slot e os três anteriores pelo menu em processos
novos. O núcleo original PCSX2 2.8.2 carregou o slot 4 e voltou ao mesmo
altar. [Return from Hades](evidence/gow2-return-from-hades.json).

GoW I cobre formatação/save/sobrescrita no slot lógico 1 em Shipwrecked
Vessel. O PCSX2 2.8.2 carregou esse save e gravou um slot lógico 2 vazio;
processos nativos novos carregaram ambos pelo menu original, sem snapshots.
O GS/Metal experimental acrescenta criação nativa do slot 3 e sobrescrita
do slot 2 da referência. O núcleo original PCSX2 carrega os três slots pelo
menu. Ele também sobrescreve o slot 3; novos boots nativo e de referência
carregam essa gravação e retornam a gameplay, com o mesmo tempo de jogo salvo.
Todos os loads de persistência usam o menu original sem snapshots de entrada.
Cards normais e o baseline de troca permanecem intactos.
[Gravações nativas](evidence/gow1-save-slots.json) ·
[Leitura independente e retorno](evidence/gow1-save-slot-interop.json).

Uma execução contínua nativa desde o slot 3 grava The Hydra Attacks
no slot 4 vazio. Os quatro slots carregam em processos nativos novos.
O núcleo original do PCSX2 também grava o slot 4 em outra cópia do cartão,
em um replay contínuo desde o menu. Os dois runtimes carregam cada gravação
do slot 4 pelo menu em boots novos e voltam ao altar.
[Gravação nativa](evidence/gow1-the-hydra-attacks.json) · [Gravação no PCSX2](evidence/gow1-pcsx2-continuous-hydra.json).

O replay de input original do PCSX2 usa RTC inicial fixo em 04/03/2020 quando
o relógio manual está desativado. Essa condição explica a data da gravação
de retorno. Os dois runtimes leem o mesmo tempo salvo e conservam a diferença
OSD de nove horas; nenhum relógio ou byte do card é normalizado.

Comparações raw devem registrar o momento do hash e mudanças próprias de
cada ferramenta, preservando o arquivo integral. Não normalizar bytes para
forçar igualdade. Perda de energia, encerramento forçado durante gravação,
outros formatos e Windows permanecem fora da validação atual.

[Evidência de armazenamento](evidence/memory-card-validation.json) ·
[Saves GoW I](evidence/gow1-save-cycle.json) ·
[Interoperabilidade GoW I](evidence/gow1-save-interop.json) ·
[Saves GoW II](evidence/gow2-save-cycle.json) · [Compatibilidade](compatibility.md).
