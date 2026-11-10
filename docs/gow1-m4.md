# God of War I — M4

**Português (Brasil)** · [English](en/gow1-m4.md)

Em **10/11/2026**, o trabalho de GoW I começou por pedido do usuário. O
adaptador de gameplay continua pendente. O diagnóstico de plataforma já é
reproduzível pela CLI Rust; resultados de GoW II não validam esse outro ABI.

```sh
scripts/cargo.sh run --locked -p ps2-reloaded -- probe-runtime gow1
```

O comando requer os checkouts fixados, preparados pelo bootstrap ou por
`scripts/fetch_upstreams.py`. Ele arquiva os objetos Git imutáveis do
PS2Recomp `c5a9d02573410a2085a4b4b831b0b68ba3515440` e do KIexster
`2d3c91dc173727058073c267bbfb27b3dab703a1`, aplica as 40 adaptações na ordem
de `scripts/compilar.ps1` e compila somente o contexto GS upstream,
inalterado, com uma pequena entrada de diagnóstico própria. O PowerShell
upstream não é executado. Não há compilação do jogo, extração de assets,
janela de gameplay ou escrita em cards. Os checkouts originais permanecem
inalterados; fontes, binário GPL e relatório ficam na área privada.

## Bloqueio reproduzido no M4

O executável de diagnóstico é Mach-O ARM64. O próprio `GSGL::Context::Create`
retornou `EGL unavailable (libEGL.so.1)`: o caminho não Windows da revisão
fixada tenta carregar a biblioteca EGL de Linux. Uma consulta independente
ao contexto nativo CGL do Mac retornou Apple M4, OpenGL
`4.1 Metal - 91.7`, GLSL `4.10`. O backend upstream usa shaders
`#version 430 core` e funções de armazenamento/barreira posteriores.

A CLI grava `report.json`, informa `context_available: false` e retorna
erro. Esse erro é o resultado esperado do gate nesta plataforma, não um
boot do jogo que passou. O teste de contexto não tenta compilar todos os
componentes EE/VU/IOP; sua portabilidade completa continua desconhecida.
[Evidência sanitizada](evidence/gow1-platform.json).

A primeira preparação privada foi descartada: o Git encontrou o repositório
externo e ignorou os caminhos dos patches, apesar do exit 0. O comando
definitivo isola a descoberta do Git com `GIT_CEILING_DIRECTORIES`, confere
a criação do contexto e registra os SHA-256 de todos os patches e do fonte
compilado. Uma execução completa pela CLI reproduziu a falha gráfica.

## Próximo trabalho necessário

Adaptar um backend existente para as APIs disponíveis no macOS, preservando
seus resultados GS, antes de integrar o runner de GoW I. Trocar apenas o
número da versão dos shaders não fornece as operações que faltam. Os
runtimes continuam separados. O manifest de GoW I recusa o build do jogo
até existir esse caminho; nenhum resultado de menu, áudio, save ou gameplay
foi declarado.

PS2Recomp/KIexster e os fontes GS derivados mantêm GPL-3.0 e seus notices.
O teste vincula esses fontes somente no binário privado, sem ligá-los à CLI
Rust nem ao runner GoW II. Uma distribuição futura exige os notices e fontes
correspondentes. [Componentes e licenças](../THIRD_PARTY.md).
