# Progresso

**Português (Brasil)** · [English](en/progress.md)

Atualizado em 2026-11-10 (America/Sao_Paulo).

- M0: auditoria e decisões em `research.md`; inventário dos 22 URLs solicitados em `evidence/upstreams.json` e revisões em `upstreams.md`.
- M1: eerecomp, vurecomp, ps2runtime, SDL2 e runner nativo compilados em ARM64. Fixture sintética executada; jogo comercial também executado com Metal no Apple M4.
- M2: CLI Rust com SDK fixado, manifests, inspect/build/run/verify/compile-vu/refresh-runtime/doctor, receipts, logs, locks e saves persistentes implementados. Dez testes Rust e quatorze Python passaram; três regressões EE e dez casos VU nativos/Wasm também passaram. Teste integrado ARM64 passou após ajustes de assinatura, incluindo VU sintética, recusa de captura inválida e relançamento após restauração de artefato.
- M3: rodada funcional consolidada. GoW II concluiu duas lutas do Colosso e validou saves no banho e no Palácio. Puzzle, elevador, cinematic de Zeus e entrada das vigas de Eastern Ramparts percorridos; controle contínuo de 35.421 frames reproduziu imagem/ciclos. Áudio ouvido limpo nos trechos confirmados. Demais cenas/save points, campanha, timing e controle físico substituto continuam pendentes. [Evidências e limites atuais](gow2-m3.md).
- M4: concluído no escopo original de integração funcional inicial; mesma base PS2 Web Recomp → wgpu → Metal por decisão explícita do usuário em 10/11. GoW I SCUS_973.99 compilou em ARM64: 103 unidades EE, 500 entradas VU e controle de 9.001 frames em Metal até o limite, com menu, cinematic e gameplay inicial no navio. O antigo probe OpenGL foi retirado da CLI e preservado como evidência histórica. [Detalhes e validação por jogo](gow1-m4.md).
- M5–M7: não concluídos.

Os onze critérios estão separados em `compatibility.md`. Snapshots de
desenvolvimento e saves do próprio jogo têm evidências distintas. O primeiro
ciclo real de memory card passou em 9/11; timing e campanha estão pendentes.

## Execuções e correções observadas

- Fixture própria: branch delay slot, branch-likely, 64 bits, FPU, LQ/SQ,
  não retorno de Exit, hashes e persistência do diretório de saves testados.
- Bash 3.2: adaptação local do port.sh; CMake VERBATIM para paths com apóstrofo.
- Kernel upstream: Exit precisa marcar unwind para não continuar código guest.
- macOS: Taskgated rejeitou assinaturas de CMake, Ninja e eerecomp em algumas
  execuções. As ferramentas locais recebem cópia em novo inode, assinatura
  ad hoc e verificação; o runner recebe o mesmo tratamento no pipeline.
  A assinatura válida em disco não impediu uma nova rejeição no CMake:
  cada build agora prepara novos inodes antes de assinar as ferramentas locais.
  Cada lançamento também usa uma cópia privada assinada do runner.
  Ferramentas globais e arquivos originais não foram modificados.
- Algumas leituras completas de arquivos ficaram bloqueadas na sessão; a
  auditoria completa de blobs foi separada do bootstrap normal. As revisões
  fixadas e o SHA-256 do wgpu continuam conferidos.

Os builds, ELF e C++ derivados dos jogos ficam somente em `.work/`, ignorados
pelo Git. Nenhuma ISO, BIOS ou asset foi copiado para os arquivos versionáveis.

## Cobertura e desempenho em investigação

O scan inicial de 3.600 frames alcançou principalmente menus/introdução:
118 unidades EE e 114 entradas VU nativas. No combate, 424 programas VU
adicionais foram registrados. O comando `compile-vu` reutiliza o compilador
upstream, preserva o binário anterior em caso de erro e atualiza o receipt
somente após relinkagem e conferência. A tradução ampliada produziu 590
entradas VU, incluindo 86 destinos de salto, compiladas e relinkadas. O manifest GoW II passa a usar
12.000 frames de exploração por padrão; cenas posteriores podem exigir
nova cobertura. Não houve alteração de clock ou reconstrução de gameplay.

A mesma cena de 1.800 frames passou de 89,34 s para 32,49 s de parede
(incluindo startup), com zero novos misses VU. Usuário relatou 60 FPS e
som aparentemente bom. Um teste separado de 300 frames comparou pelo
menos 152.100 amostras VU contra o interpretador upstream sem divergências.
Condições e escopo em `evidence/gow2-performance-after.json` e
`evidence/gow2-vu-check.json`; isso não certifica temporização de hardware.

Durante a relinkagem, `ar` ficou bloqueado em `read` de um objeto anterior.
Amostragem identificou a leitura; uma cópia limitada e seu arquivamento
completaram. Os 118 objetos EE foram renovados com bytes/hash conferidos,
originais mantidos em backup privado; a relinkagem então concluiu. A causa
da E/S do host não foi determinada. Nenhum fonte ou instrução guest mudou.

Os seis links suplementares enviados pelo usuário foram auditados por
revisão, licença e fonte. Decisões em `additional-upstreams.md`, inventário
em `evidence/additional-upstreams.json`. Nenhum runtime adicional foi
incorporado ou executável de terceiros instalado.

## Fechamento do primeiro milestone funcional

- `scripts/check.sh`: passou (formatação, cinco testes Rust, Clippy sem
  warnings e seis testes da CLI).
- `scripts/native_smoke.py`: passou, incluindo build ARM64 em caminho com
  espaços/apóstrofo/acentos, expectativas EE, recusa de artefato alterado,
  relançamento após restauração, VU sintética incremental e captura inválida.
- `scripts/bootstrap.sh`: repetição completa passou; SDL2 e ferramentas
  nativas recompilaram no prefixo local, sem instalações globais.
- `verify gow2`: hashes e arquitetura conferidos após a cobertura ampliada.
- CLI release executou o build atualizado de GoW II sem janela por 60
  frames e encerrou pelo limite solicitado. O teste de combate/janela foi
  separado, confirmado pelo usuário a 60 FPS com áudio aparentemente bom.

Logs: `evidence/check.log`, `evidence/native-smoke.log`,
`evidence/bootstrap.log`, `evidence/gow2-verify.log` e
`evidence/gow2-cli-run.log`. Campanha completa, saves do próprio jogo,
equivalência de timing e adaptador GoW I continuam pendentes. O status
`fingerprinted-unverified` é mantido para a revisão, sem certificação ampla.

## Avaliação do tutorial, áudio e alvo 4K

O usuário apontou baixa legibilidade no tutorial, especialmente o ícone do
Quadrado, e estalos nas cinematics. O trecho foi reexecutado e capturado pelo
próprio runner. A revisão automática recusou o helper de captura de desktop
que poderia solicitar permissão persistente de Screen Recording.

- O frame de 512×448 já mostra o contorno fraco/incompleto do Quadrado.
  O atlas da fonte, decodificado sem filtro da VRAM de um snapshot privado,
  tem 256×256 e glifos definidos. O trace mostra que o Quadrado usa doze
  primitivas sem textura, em um desenho separado das letras.
- A comparação parte do mesmo snapshot no frame 9.900 e avança até 9.902.
  Em 2×, o framebuffer é 1024×896, o Quadrado fica completo e o texto melhora.
  A causa exata do resultado em 1× ainda exige referência PS2/PCSX2 e análise
  de cobertura, alinhamento e amostragem.
- No teste 2×, 900 frames de combate levaram 29,39 s incluindo startup.
  As últimas amostras ficaram aproximadamente em 39–43 FPS de apresentação;
  a fila SDL chegou a 0 ms e o usuário ouviu áudio distorcido. Esse modo não
  foi adotado como padrão. Fila vazia indica risco de starvation, sem medir
  exatamente os underruns no hardware de áudio.
- A auditoria headless da introdução contou 7.917.248 frames PCM, sem estouro
  no produto do volume master e sem diferenças para o cálculo sombra em
  64 bits. Isso afasta essa hipótese nesse trecho, sem explicar todos os estalos.
  Sete capturas VU adicionais geraram 17 entradas válidas (dez destinos de
  salto) em teste privado; ainda não foram incorporadas ao build funcional.
- O build funcional mantém 590 entradas VU e padrão 1×. Observadores, atlas,
  capturas, WAV e snapshots permanecem em `.work/`. Metadados públicos em
  `evidence/gow2-quality-review.json`.

### Próximos passos no plano

1. Validar os controles no jogo e o ciclo real salvar → fechar → reabrir →
   carregar. Teclado completo implementado e conferido no protocolo SIO2;
   controle físico e save points continuam pendentes.
2. Ampliar os testes e a escuta das cinematics e do combate. Os trechos
   finais desta sessão passaram sem falta de PCM; ainda faltam sessões
   longas, sincronismo e cobertura de outras cenas. Distinguir falta de
   amostras de clipping antes de mudar mixer, volume ou buffering.
3. Comparar fontes e efeitos com uma referência independente e testar
   rotas/timing; os símbolos AA1 já foram corrigidos em 1×.
4. Validar GoW I (M4) na mesma base PS2 Web Recomp de GoW II, com código recompilado e saves próprios (direção corrigida em 10/11).
5. Medir e otimizar GS/GPU no backend existente para sustentar resoluções
   maiores com a cadência original e áudio estável, incluindo o alvo 4K.

### Correção dos ícones em 1× e atualização do runtime

O contorno incompleto do Quadrado foi reproduzido na GPU e no software.
O GS ignorava AA1 nos triângulos sem textura usados pelo ícone. A adaptação
de cobertura recuperou os contornos em 512×448, com mudança restrita a 212
pixels na região dos símbolos no frame comparado. O executável padrão já
recebeu a correção; as letras texturizadas permanecem em avaliação. Escopo,
limites e reprodução em [gs-aa1.md](gs-aa1.md).

Oito testes Rust, seis da CLI e quinze casos GS sintéticos passaram. A
comparação na Metal verificou cobertura e profundidade exatas e diferença
máxima de um nível por canal. O teste integrado também passou com o novo
`refresh-runtime`, verificando a preservação das fontes/objetos EE/VU e dos
saves. O comando permite atualizar somente o host de um build existente.

Uma primeira coleta detalhada de áudio coincidiu com desempenho menor. Na comparação
direta dos executáveis sem instrumentação, 600 frames do mesmo combate
levaram 10,11 s no anterior e 10,10 s no corrigido após carregar o snapshot.
Uma coleta leve, com relatórios guardados em memória até o fim da execução,
teve mediana de apresentação de 60,6 FPS no combate.

Rodadas posteriores oscilaram também com o executável anterior imutável:
900 frames levaram 22,69 s após carregar o snapshot no anterior e 22,91 s
com o pipeline AA1 separado. Uma cópia materializada em diretório temporário
também não recuperou a taxa anterior. Essas rodadas não sustentam uma
conclusão de 60 FPS estáveis ou de regressão causada pelo patch. A cena comum
nesse protótipo usava o shader original; somente lotes elegíveis usavam AA1.
Esse escopo foi substituído pela implementação geral descrita abaixo.

O início do trecho de cinematic testado ainda teve amostras de 51–55 FPS
e repetidas filas SDL vazias, coerentes com os estalos relatados. Essa
contagem não equivale a underruns medidos no hardware. Nenhum ganho de áudio,
clock ou mixer foi alterado. A investigação de produção/esperas continua.
Evidência: `evidence/gow2-gs-aa1.json`.

### Continuação do M3: fila macOS e teclado completo

Foi reproduzida uma falha de notificação da fila GS: o produtor notificava
um atômico enquanto o consumidor esperava uma condition variable no macOS.
A adaptação usa a mesma espera/despertar por endereço, com APIs públicas
do macOS 14.4+. Dezoito casos sintéticos passaram. O áudio das cinematics
continua pendente de escuta e estabilização; as coletas posteriores ainda
registraram filas SDL vazias. Detalhes em [gs-queue.md](gs-queue.md).

O teclado recebeu analógico direito em I/J/K/L e L3/R3 em U/O, preservando
as teclas anteriores. Dezesseis casos percorreram o poller real do host e
conferiram respostas SIO2: direções, diagonal, soltura, opostos, cliques,
coexistência com gamepad e isolamento da porta 2. Não houve validação com
controle físico. Mapeamento em [input.md](input.md).

O teste integrado completo passou novamente com Metal real: fixture EE,
quinze casos AA1, dezoito de fila, dezesseis de input, refresh sem mudar
fontes/objetos EE/VU ou saves, integridade e VU incremental. Logs em
`evidence/native-smoke.log`; dados comerciais permanecem privados.

O usuário explicitou **até 4K** como alvo para GoW I e GoW II. O plano passa
a exigir dimensões internas e de saída medidas separadamente, proporção
correta, UI legível e cadência original (meta de gameplay NTSC de 60 FPS;
filmes GoW II NTSC a 30 FPS). Renderização 4K em tempo real no M4 ainda não
foi demonstrada. O runtime atual limita `PS2_SCALE` a 1–3; ir além exige
adaptar e validar recursos, limites e desempenho do backend, além de expor
configurações em Rust. Uma saída 4K sozinha não comprova renderização interna 4K.

Para esse alvo, reaproveitar a separação existente: Rust/REA SDK seleciona
e persiste configurações; GS/wgpu/Metal desenha em resolução maior. O SDK
fixado já contém tipos de resolução e opções de UI para tamanhos comuns,
incluindo 4K; essa UI ainda não foi integrada aqui. A referência PCSX2 é o
modelo de escala interna e a medição de FPS/VPS/velocidade e custos do GS.
Escolher a escala no runtime não exige recompilar o código original do jogo.

### AA1 geral, mixer e transporte SDL — 5/11

Revisadas as 28 referências registradas, com 347 fontes/documentos e consulta
aos HEADs atuais. A comparação do SDK Akita v0.4.3 não revelou implementação
GS/SPU2: as mudanças são de Windows/PE/recursos/antivírus. Mantido o pin atual.
Relatório e tabela por projeto em [aa1-audio-research.md](aa1-audio-research.md).

O protótipo restrito foi substituído por linhas/triângulos AA1 gerais,
incluindo textura, Gouraud, fog, ABE desligado, outros alphas e PABE.
Interpolação conserva atributos constantes e fog usa 256−f. Os dois shaders
recebem essas correções gerais. Sem condição por jogo, frame ou coordenada.

Uma ferramenta privada compila funções SW PCSX2 inalteradas separadamente,
produzindo fatos de entradas sintéticas próprias. 1.600 geometrias e 53.869
fragmentos exatos; matriz CPU e Metal com 28.800 desenhos cada, sem diferenças
nos critérios. Alpha/Z/RGB plano exatos; Gouraud admite um nível. Mais 1.800
desenhos por escala 2× e 3× preservam as amostras nativas. Não equivale a
replay completo no PCSX2 nem certifica toda textura/precisão GS ou hardware.

O mixer SPU2 tinha overflow real no produto mix × master. Com 24 vozes
positivas, reproduziu −144 em vez da saturação 32767. Produto e diagnósticos
passam a int64; seis casos com sanitizer passaram. O trecho de cinematic
auditado antes não atingia esse limite, portanto não prova sua causa.

O host agora usa ring SPSC e callback SDL, prefill 64 ms, backpressure sem
descarte, rampas transitórias 2,67 ms e drenagem limitada no fechamento.
PCM estável preservado. Testes: 200.000 frames concorrentes, ThreadSanitizer,
SDL dummy com todos os 4.800 frames drenados e sem underrun. Um compile de
input atingiu o prazo sem diagnóstico; repetição completa passou.

Runtime padrão atualizado para `74c946af85257e996a3a694129bdef4f3a488d9a35adad2372582f34d17cbe48`,
com backup do anterior. Tamanho/mtime dos 157 C++ e 157 objetos do jogo foram
preservados; nenhum save real existia para comparar. O fixture sintético
também valida conteúdo de EE/VU e preserva um marcador de save.
Recaptura interna Metal do frame 9.902 mantém 512×448 e símbolos completos.

O teste de combate detectou 23 faltas de PCM em 600 frames; outra rodada
detectou 32 em 900. Todos os frames produzidos foram consumidos, sem
descarte pelo ring. Comparação de 900 frames após carregar o snapshot:
16,76 s no anterior e 17,57 s no novo, com condições de host não controladas.
Não prova áudio resolvido ou 60 FPS estáveis. Rampas não corrigem produção
persistentemente lenta. O snapshot 9.000 atravessa o combate em poucos segundos,
então suas faltas não foram atribuídas só à cinematic. Um novo checkpoint,
confirmado visualmente no filme, permitiu medir frames 6.000→7.800: 30 s,
1.440.032 frames estéreo produzidos/consumidos, zero faltas de PCM, mediana
de apresentação 59,9/s. Isso não certifica escuta, filme inteiro ou imagens
únicas do vídeo a 60 FPS. PCSX2 usa SoundTouch adaptativo; a alternativa foi
estudada e registrada, ainda sem ativá-la. Resultados em
`evidence/aa1-audio-validation.json`.

Referências: [observações GoW I no PCSX2](https://github.com/PCSX2/pcsx2/issues/4485),
[Tim Moss sobre resolução de GoW II](https://timmoss.blogspot.com/) e
[Tim Moss sobre NTSC/PAL e filmes](https://timmoss.blogspot.com/2007/02/last-week-of-school.html).


Validação integrada final passou com Metal real, incluindo as matrizes CPU/GPU,
relinkagem preservando EE/VU e marcador de save, recusa de artefato adulterado,
VU incremental e gravação VU inválida. Uma tentativa anterior restaurou o
runner após encontrar Ninja local ausente; ele foi recuperado do backup do
projeto e a repetição completa passou. A causa do desaparecimento não foi
estabelecida. `verify gow2` passou e os dois checkouts upstream ficaram limpos.
Logs públicos sintéticos em `evidence/native-smoke.log`; capturas e snapshots
do jogo permanecem privados. Oito testes Rust, seis CLI, fmt e Clippy passaram.

### PS2 Reloaded e cadência da janela — 5/11

Nome oficial aprovado: **PS2 Reloaded**, pacote/CLI **ps2-reloaded**. O RE
também remete a engenharia reversa. O nome anterior dos diretórios privados
e `PS2RECOMP_PROJECT` foram preservados para não deslocar estado ou saves.
A régua aceita é igualar/superar as referências por capacidade demonstrada,
com correções gerais, comparação reproduzível e sem reconstruir o gameplay.

O perfil apontou esperas de drawable no main que também atendia a UI.
O runtime reconfigurava a superfície até em Timeout/Occluded, contrariando
a validade transitória documentada pelo wgpu-native fixado. Quinze casos
com Metal real reproduziram a falha anterior e passaram com a correção.
Um par de 900 frames com minimizar/restaurar registrou 478→1 configurações
e 13→2 faltas de áudio; não é benchmark geral.

O consumidor GS/Metal existente agora usa um worker no macOS; SDL/AppKit
fica no main. Resize/progresso são atômicos. Estatísticas seguem o FIFO
existente e aguardam o consumidor; teste falhou na base e passou no fix.
200.000 publicações/resize concorrentes passaram, inclusive ThreadSanitizer.
Pools locais têm teste de destruição real Objective-C. Diagnóstico não
mostrou falta de pool nas três threads do host; 2.533 avisos em onze outras
threads permanecem sem causa conclusiva. Não declarar esse problema resolvido.

Duas comparações limpas, em ordem inversa e com o mesmo binário/cena,
registraram duas faltas em cada controle com GS na UI e zero no worker.
Mínimo do contador GS subiu de 29,8/30,0 para 59,0/58,9 por segundo;
mediana permaneceu próxima de 60. O contador inclui comandos consumidos
com janela oculta; não são imagens únicas do jogo. Percentual GPU upstream
é estimativa extrapolada, não utilização real. Relatório:
[native-cadence.md](native-cadence.md); rascunhos C10/C11, nada publicado.

O pipeline sintético integrado com Metal passou: AA1, superfície, fila,
input, stats, handoff, pools, mixer, callback, relinkagem com preservação
de EE/VU e marcador de save, adulteração e VU incremental. Check normal e
build release da CLI passaram. Checkouts upstream permaneceram limpos.

Runner padrão atualizado para
`08a9bc7bbe3a96bcc39ad92acda134df8c37cea956fe74f1b0c5d4f37fd4cd7a`.
Backup do anterior mantido. Tamanho/mtime dos 157 C++ e 157 objetos EE/VU
não mudaram; não havia save real para comparar. Uma tentativa de hash de
todo o conteúdo ficou bloqueada em `unit_003E.cpp` e foi interrompida;
não atribuir causa ao sistema de arquivos sem evidência. O fixture integrado
também confere conteúdo das fontes. Saves não foram criados ou alterados
no diretório persistente pelos testes reais; todos usaram cards privados.

No runner final, combate de 900 frames consumiu todos os 720.000 frames
estéreo e cinematic 6.000→7.800 consumiu 1.440.032, ambos com zero faltas
de PCM e mediana do contador GS 59,9/s. Recaptura interna Metal do tutorial,
frame 9.902 em 512×448, manteve exatamente o SHA do frame anterior.
Probe privado redimensionou a janela duas vezes e enviou SDL_QUIT: parou
por `window closed`, drenou 148.000 frames estéreo e encerrou normalmente.
O clique físico no botão de fechar não foi testado. Dezesseis PIDs registrados
nos testes já não existiam na conferência; o inventário interrompido também
foi encerrado. Escuta, sincronismo, campanha e save point continuam pendentes.
Dados: `evidence/native-cadence.json`.

Limpeza do SDK executada com preview e lista explícita de 39 binários/objetos
duplicados desta investigação: cerca de 799,4 MiB liberados. Runner padrão,
backup anterior, Cargo, ferramentas, código EE/VU aquecido e evidências
preservados; nenhum save entrou na lista.

### Organização Git e documentação bilíngue — 5/11

Preparado o primeiro histórico por tema: base e pins, integração nativa,
regressões/evidências, documentação e CI. Guias PT/EN têm índice e navegação
por idioma. Caminhos pessoais de dezesseis arquivos de evidência foram
substituídos por placeholders; originais permanecem privados em `.work/`.
Fixtures contêm somente entradas sintéticas/fatos numéricos; seu hash é
conferido no check de publicação. Aviso MIT do upstream preservado.

O contrato da CLI agora tem nove snapshots com helper do SDK e versão
mascarada. Um teste Rust adicional e sete regressões de higiene passaram,
além dos checks existentes. CI verifica Rust/CLI e higiene no Linux, sem
alegar execução nativa de jogo nessa plataforma. Actions e fontes têm pins;
permissão padrão somente leitura. Templates de issue/PR e CODEOWNERS preparados.
Não há publicação automática de release ou mensagem a upstream.

A auditoria genérica do template SDK foi executada numa cópia só de fontes.
Ela exige layout Win32/GUI/release diferente desta fase e marcou até o nome
Reloaded como indício de DRM na primeira linha de AGENTS. Isso não identifica
um binário modificado: é um falso positivo de texto. Nenhum waiver foi criado;
a validação nativa permanece nos checks e evidências específicos do projeto.
O primeiro scan gitleaks 8.30.1 de arquivos publicáveis não encontrou segredos.

### Persistência de cards e teste de controles — 5/11

Iniciada a primeira etapa do plano, usando apenas card privado e inputs
normais no jogo. A inspeção de SIO2 encontrou falhas de armazenamento reais:
dirty era limpo antes do I/O e o destino era truncado diretamente, sem flush
forçado no encerramento. Seis regressões foram reproduzidas na base fixada.
Oito casos próprios exercitam o protocolo SIO2 e arquivos reais, incluindo
reabertura em processo novo, recuperação de diretório, escrita parcial,
hard link, encerramento, falha no encerramento e recusa de arquivo truncado.

C12 segue o contrato de swap do fsx do SDK com helper C++ estreito: temporário
exclusivo, escrita/flush/sync/close conferidos e rename depois de completo.
Falhas mantêm o destino e dirty para retry. Shutdown força o commit e reporta
erro como motivo final e código não zero. Leitura exige raw 528 bytes/página
com 8.650.752 bytes. Não muda comandos do card, dados ou lógica do jogo.
Patches exatos no staging, checkouts upstream originais e snapshots compatíveis.
Método/limites: [memory-cards.md](memory-cards.md).

Check normal passou com dez testes Rust e treze Python, fmt e Clippy.
Integração sintética completa com Metal passou, incluindo os oito casos e
refresh/VU incremental. Runner local atualizado para
`0043705b1faacbfa422b9f45fe78e545cb7b3256d93d8a7ea7a9a1f12a785ba4`;
157 fontes e 157 objetos EE/VU mantiveram tamanho/mtime e backup foi guardado.
O diretório persistente real continuava vazio. Campanha e ciclo real de save
point continuam pendentes; regressão de armazenamento não os substitui.

### Fontes das orientações e apresentação HiDPI — 5/11

Usuário confirmou áudio limpo nos dois trechos curtos de combate e som
aparentemente correto na sessão livre. A observação visual foi delimitada:
qualidade/suavização das letras de mensagens e tutoriais, sem relação com
ausência dos símbolos X/O.

Quatro campos da mesma cena GS foram reproduzidos no PCSX2 oficial v2.8.2,
software em 1×. O recorder privado foi corrigido para preservar Q e usar
32 bits em UV/FOG do GSVertex. A hipótese de diferença no layout de VRAM
não se confirmou: importação direta corrigida e transferência lógica
PSMCT32 convergiram. Teste próprio de textura/sprite calibrou o replay.
Imagens anteriores inválidas foram excluídas dos resultados. No campo
equivalente, erro médio da região das letras: 1,58 nível por canal em 255.
Não é boot independente nem prova de fidelidade total ou hardware PS2.

O monitor usa backing 2×; a janela 960×720 apresenta em 1.920×1.440.
O filtro upstream conserva interiores de pixels ampliados, realçando degraus.
O padrão PCSX2 BilinearSmooth usa reconstrução suave. C13 altera somente
essa amostragem no blit existente. Raster interno 512×448 e SHA do frame
9.902 são preservados, sem máscara de fonte ou alteração do jogo/atlas.

Sete casos Metal comparam o shader com um sampler linear do hardware:
identidade exata, escalas inteiras/fracionárias, redução, proporções e clamp.
Base passa identidade e falha em 2×; fix passa todos. Um buffer de teste sem
COPY_DST foi corrigido antes da comparação registrada. No mesmo tutorial
ampliado, 95.418 pixels da área de orientações excediam tolerância de um nível
com o filtro anterior; zero com o novo. Relatório:
[font-presentation.md](font-presentation.md), `evidence/font-presentation.json`.

Check normal e integração sintética completa com Metal passaram, incluindo
AA1, áudio, cards, refresh e VU incremental. Runner atualizado para
`1c7d632f388c29f4d5305f741e8f34295cf67f328009d2a6b6b99892b32223a1`.
Backup mantido; 157 fontes e 157 objetos EE/VU preservaram tamanho/mtime.
Diretório persistente real continuava vazio. A sessão livre anterior permanece
em outra cópia do executável; o ciclo de save point segue pendente.

C12 foi publicado no branch privado e [PR 1](https://github.com/eventanilha82/ps2-reloaded/pull/1),
com CI aprovado. C13 fica num branch separado sobre C12 para revisão própria.

### Retirada do experimento visual e diagnóstico do DualShock 4 — 5/11

O usuário recusou suavização de apresentação como solução para fidelidade GS.
O runner e seu receipt foram restaurados ao C12
`0043705b1faacbfa422b9f45fe78e545cb7b3256d93d8a7ea7a9a1f12a785ba4`,
com bytes conferidos. C13 continua como experimento no histórico/branch;
retirar sua aplicação no fonte e restaurar também stages antigos antes do
próximo refresh continua pendente. Não tratar bilinear como correção do PS2.

O controle Sony Bluetooth foi identificado, mas a entrada física é parcial.
Um painel privado próprio mostra todos os botões, ambos os analógicos e os
gatilhos, grava JSONL e captura somente seu próprio framebuffer SDL. Reutiliza
o poller host e o SIO2 reais. Os dois analógicos, D-pad, ombros, gatilhos,
L3/R3, SHARE, OPTIONS, PS e clique do touchpad produziram entradas no SDL;
os quatro botões frontais não produziram eventos nessa sessão.

A leitura independente via GameController da Apple encontrou perfil estendido
sem remapeamento e entradas de referência ativas, mantendo os quatro frontais
em zero. Uma captura IOKit somente de leitura recebeu 11.699 relatórios HID.
Na sequência confirmada pelo usuário L1 → quatro frontais → L1, os dois pulsos
L1 apareceram e nenhum bit frontal apareceu. Isso localiza a ausência antes
do SDL/SIO2 nessa captura, sem provar defeito físico: o macOS expõe um
dispositivo HID intermediário. Reconectar não resolveu segundo o usuário.
Após inspeção/remontagem, o teste posterior confirmou USB de dados no IOKit e
no IOUSBHostDevice. A captura independente recebeu 37.969 relatórios USB de
64 bytes: D-pad, L1/R1 e gatilhos responderam, mas nenhum bit dos quatro
frontais apareceu; o usuário confirmou a falha pelo cabo. A evidência USB é
do coletor IOKit, separado da seleção de portas do painel SDL após hotplug.
O sintoma persiste fora do Bluetooth e antes de SDL/SIO2. Falha do conjunto
de contatos do controle é hipótese, sem identificação de peça ou reparo.
Comparação em outro aparelho continua pendente.

O painel foi relançado com seleção do controle ativo após transição BT/USB
corrigida somente no diagnóstico privado. Depois, o usuário relatou L2 ao
pressionar Quadrado muito forte. No teste apoiado pelas empunhaduras, com
gatilhos livres, informou que só ocorre sob força excessiva. O prefixo
preservado do coletor USB registrou Quadrado em zero e pulsos de L2 até
18/255. Isso é compatível com carga mecânica/contato intermitente, mas não
identifica a peça nem comprova um curto. Reencaixe/inspeção e outro aparelho
continuam pendentes; não foi alterado mapeamento do runner.

O usuário identificou a placa como JDM-011 e relatou ponte na própria placa.
A imagem enviada mostra a fileira de contatos da película, mas não quais
dois pads foram unidos nem um GND confirmado. Mapas de PCB/vias de RDC
(Acidmods) foram consultados para essa revisão; não foi identificado esquema
completo verificado da JDM-011. O mapa documenta os quatro frontais como
ativos em nível baixo, acionados por sinal ao GND. Esse teste inicial não
permitia descartar a película/retorno ou concluir defeito no processador.

No acompanhamento de 05/11, foi localizado o pinout dos 18 contatos no guia
de Gummo (Shoryuken/SuperCombo), que inclui explicitamente a JDM-011. Após
orientação de ponte entre 9 (GND) e 14 (Quadrado), o usuário relatou sucesso.
O painel confirmou sete registros ativos do Quadrado em SDL e sete respostas
correspondentes no SIO2 (máscara `0x7fff`); não são sete acionamentos físicos
independentes comprovados. O prefixo de eventos foi preservado em `.work/` e
seu hash está nos metadados públicos. O caminho da placa até o SIO2 funciona
para esse botão sob ponte. Película, interface de contato e assentamento
passam a ser as hipóteses principais, sem identificação da peça defeituosa.
Nessa primeira etapa, os outros três frontais, o retorno ao acionamento físico
normal e eventual reparo ainda estavam pendentes. Não houve medição elétrica
do GND ou confirmação fotográfica dos pontos realmente usados.

Na sequência, o usuário confirmou os quatro frontais funcionando com fios.
O painel registrou Cruz, Círculo, Triângulo e Quadrado no SDL e no SIO2 com
os bits correspondentes, conforme novo prefixo preservado e hash nos
metadados. As quatro entradas da placa funcionam sob ponte; a investigação
se concentra na película, interface de contato, retorno comum e assentamento.
Não foi identificada uma peça específica defeituosa nem validado o acionamento
físico normal após reparo. Próximo passo: inspeção/reencaixe do conjunto com
alimentação desconectada e novo teste sem as pontes.

O usuário também relatou tentar outra borracha dos frontais sem restaurar a
resposta. Condição/compatibilidade dessa borracha não foram verificadas
independentemente. Isso reduz a suspeita da borracha original, sem comprovar
uma ruptura específica: retorno comum ou contato da película seguem como
hipóteses. A identificação de um ponto de retorno na película depende de foto
da própria peça antes de orientar uma ponte localizada de GND.

Uma mudança candidata de prioridade do controle sobre o teclado passou em
18 casos sintéticos até SIO2; check normal passou. Ela não foi instalada no
runner nem explica botões ausentes nos relatórios HID. Dados sanitizados:
`evidence/controller-input-diagnostic.json`. Controle físico completo, ciclo
real de save point e campanha permanecem pendentes.

### Retomada do desenvolvimento — 6/11

O usuário encerrou o diagnóstico do controle anterior e decidiu comprar
outro. Evidências privadas e metadados foram preservados, sem diagnosticar
uma peça específica ou declarar o controle reparado. A validação física
completa será retomada com o substituto; a investigação de hardware deixa
de bloquear a fidelidade gráfica do projeto.

C14 foi reproduzido novamente em staging próprio a partir dos preimages:
a base falha em prioridade do analógico direito, o candidato passa nos
dezoito casos SIO2. Check normal passou. O runner C12 ainda não recebeu
essa mudança; a aplicação virá junto do refresh após retirar C13 do fonte.
Primeiro trabalho gráfico: impedir a reativação da apresentação suave em
stages antigos e depois validar a composição PCRTC do runtime existente.

C13 foi retirado da aplicação no fonte: uma entrada de identidade com hash
fixado restaura o blit original em stages novos/antigos. A regressão falhou
na política suave e passou após a restauração. Os sete testes que exigiam
essa política foram retirados, preservando os resultados históricos.
Check normal e suíte sintética completa Metal passaram. Uma tentativa sem
acesso ao adaptador e um timeout de compilação de input precederam a rodada
completa aprovada; não foram transformados em sucesso ou waiver.

O refresh real foi recusado após Ninja local desaparecer na execução da
ferramenta de build, apesar de a assinatura ter sido conferida. O mecanismo
restaurou o runner C12 e preservou o receipt. As 157 fontes/157 objetos EE/VU
mantiveram tamanho/mtime; o diretório de saves seguia vazio. O staging já
conserva o blit original. Causa do desaparecimento não estabelecida; Ninja
foi recuperado do backup privado, sem instalação global. Evidências:
`evidence/presentation-withdrawal.json`. Nova aplicação no runner pendente.

A auditoria de PCRTC também confirmou que as imagens PCSX2 `fr...` anteriores
são dumps de `GetOutput`, antes da mistura dos circuitos. São referência de
framebuffer, sem validar o scanout composto final. Um caso sintético próprio
com dois buffers reproduziu a seleção indevida do circuito 2 no runtime.

### C15 aplicado: composição PCRTC geral

A regressão vermelho/azul com PMODE `0x8023` falha na base. A implementação
compõe os dois circuitos no scanout CPU/Metal existente, conservando formatos,
retângulos, magnificação e background capturado. São 31 casos CPU e 547
CPU/Metal em cada escala 1×/2×/3×, incluindo ALP/alpha contra o blender fixo
da GPU. Check normal e integração sintética Metal completa passaram, incluindo
restauração de blit obsoleto, cache EE/VU e marcador de save.

O refresh real passou após recuperar Ninja; `verify gow2` passou. Runner
`59414ee8ddfb2e2e1f177db974b0028811d7d3540906dd211caf686c58cb1c60`,
agora com C14/C15 e blit original. As 157 fontes/157 objetos conservaram
tamanho/mtime, o receipt confere e saves permaneceram vazios e preservados.
O tutorial foi recapturado em 512×448 no frame 9.902. Os dois circuitos do
jogo leem o mesmo buffer com uma linha de diferença e ALP 128/255; o resultado
agora inclui essa mistura, sem mudar atlas ou lógica guest. Ambos os probes
pararam no limite 9.906 com o mesmo total de ciclos.

Um par de combate com janela Metal, sem captura e com áudio SDL dummy,
executou 900 frames por build: mediana do contador de apresentação 56,9/s
em ambos; cada um consumiu 720.000 frames PCM, sem falta. Não mede imagens
únicas, escuta física ou desempenho estatístico; startup/cache diferiram.
Detalhes e evidência sanitizada em [gs-pcrtc.md](gs-pcrtc.md).

Próxima validação gráfica: referência independente da cena após a mistura,
separando PCRTC e deinterlace. Depois, ciclo real de save point e sessões
longas de áudio/sincronismo; controle físico aguarda substituto. GoW I e
resoluções maiores continuam no plano, com seus próprios critérios.

### Referência final e sampler C16 — 7/11

Foi reutilizado o PCSX2 v2.8.2 já existente. Nenhum novo PCSX2 foi instalado
ou compilado. As capturas válidas saíram do motor pelo comando de quadro
único, com configuração privada. O primeiro probe tinha a subpasta macOS
de INI incorreta e encerrou antes do replay; foi descartado. A cópia de
Downloads deixou de estar nesse caminho; a cópia anterior do projeto tem
o mesmo hash do executável e foi reutilizada. Causa da indisponibilidade
não estabelecida. As instâncias de referência foram fechadas e aguardadas.

Um padrão vermelho/azul próprio confirmou RGB 128/0/127 após a composição.
No mesmo tutorial, 512×448, a referência pós-mistura confirma C15: erro
médio no recorte das fontes 6,076 → 1,536 níveis por canal. Automático/Off
produziram PNGs idênticas no quadro mantido; isso não valida entrelaçamento
em movimento ou FFMD=1. O prefixo original de comandos e a VRAM são
preservados; o período de captura posterior contém somente campos mantidos.

A diferença residual de cor levou a outro caso geral: sampler bilinear
float/arredondado em vez de pesos GS de quatro bits e truncamento por eixo.
Oito texturas 2×2 próprias produziram 4.096 valores RGBA independentes no
PCSX2, incluindo UV e STQ. O teste válido falha em 3.526 amostras na base
CPU/Metal; o candidato fica exato. Um driver inicial usava os campos ST
em vez de UV e foi corrigido antes dessas contagens; essa tentativa não
é evidência de defeito do runtime. Erro de logging do primeiro build
isolado também foi descartado.

O candidato privado, alterando só shaders, parou em 9.906 com os mesmos
48.693.531.739 ciclos do trecho anterior, sem mudar runner/receipt canônicos.
Erro médio RGB total 4,187 → 0,447; no recorte das fontes 1,536 → 0,119.
Vinte e quatro de 19.344 pixels do recorte ainda diferem acima de dois níveis.
Check normal, `check.sh --native` e pipeline completo com Metal passaram.
A regressão final desenha a referência tanto em pontos quanto em interiores
AA1, com 4.096 comparações exatas por caminho CPU/Metal; escala efetiva da
GPU conferida em 1×/2×/3×. [Método e limites](gs-texture-filter.md).

A primeira integração nativa recusou o checkout por índice Git ausente e
lock antigo sem processo proprietário. Os 110 blobs de trabalho e as 110
entradas do lock conferiram com a árvore fixada. Lock preservado em backup
privado, apenas o índice reconstruído; nenhum fonte upstream foi escrito.
A integração completa passou depois dessa recuperação de metadados.

Refresh aplicado: runner
`bf746e208d1331522c3b0c805e13f9cd8b404593b9302ae1d860ed0cf1ddbf32`.
Backup C15 preservado; os 157 pares EE/VU mantiveram tamanho/mtime, receipt
válido e saves persistentes preservados, ainda vazios. `verify gow2` passou
em 66,55 s; uma tentativa com limite de 30 s foi encerrada/aguardada antes
da captura. A recaptura canônica em 1× reproduziu exatamente a imagem do
candidato e parou em 9.906 com os mesmos 48.693.531.739 ciclos.

O checker genérico do SDK foi interrompido após 220 s com achados parciais
de template Win32/GUI/release e varredura de caches ignorados. Essa execução
não valida a fase CLI nativa definida em AGENTS/CONTRIBUTING; nenhum waiver
foi adicionado. Os checks nativos do projeto foram concluídos separadamente.

Um par de combate com janela Metal, sem captura e SDL dummy, executou
900 frames por build: medianas do contador 58,9/s no C15 e 58,8/s no C16.
Cada execução consumiu todos os 720.000 frames PCM sem falta e parou em
12.900 com 63.409.652.408 ciclos; processos aguardados. Amostra sequencial
com startup/cache diferentes; não mede imagens únicas, escuta ou desempenho
estatístico. Evidências sanitizadas e rascunho C16 atualizados em PT/EN.

Próximo marco: ciclo real de save point, fechar/reabrir e carregar o progresso;
depois sessões longas de áudio/sincronismo. Controle substituto, GoW I e
resoluções maiores continuam com critérios próprios, ainda pendentes.

### C17 e retomada do ciclo de save point — 7/11

A navegação privada retomou o snapshot do balcão antes do Colosso no runner
C16, com card novo separado e saves persistentes preservados. O save point
ainda não foi atingido. Tentativas de carregar a balista precisaram confirmar
o tutorial; o disparo sem atordoar o chefe não completou a luta. São tentativas
de navegação, sem falha de armazenamento demonstrada.

A inspeção encontrou um defeito geral na entrada por script: a lista
`--axis` centralizava os quatro eixos, anulando as direções de analógico
`--press` e continuando a sobrescrever entrada ao vivo depois do último evento.
Vinte verificações próprias usam parser, aplicação de input e pacotes SIO2
reais; a base diverge em treze. O candidato compõe ambos os sticks, conserva
a precedência do eixo explícito durante o hold e libera a entrada após a
fronteira final; passou nas vinte. Não muda input físico ou lógica do jogo.
Check normal/nativo e rodada Metal completa passaram. Runner C17 aplicado,
`faebdb848f01e9dcc970c321ea32f65c05c195285157f5996474ab4aa8234be0`,
com refresh/verify aprovados e os 157 pares EE/VU e saves preservados. Metadados:
`evidence/scripted-input.json`.

### Checklist mestre e ponto de retomada — 8/11

Os marcos M0–M7 foram confrontados com o pedido original em
[master-plan.md](master-plan.md), com versão EN. M0–M2 estão entregues no
escopo inicial macOS/CLI; M3/M5/M6 são parciais; M4/M7 seguem pendentes.
C17 está aplicado e verificado localmente. A retomada do combate mantém o
snapshot privado do frame 27.369; não há processo do workspace em execução
na conferência nem save de jogo no card privado ou no diretório persistente.
O ciclo real de save point permanece aberto e não é inferido dos oito testes
de armazenamento ou dos vinte de input.

### Save real, carregamento a frio e sessão longa — 9/11

A primeira luta do Colosso foi concluída por comandos normais, sem alterar
instruções ou atributos do jogo. Após nadar pelo banho de Rhodes e quebrar
a barreira submersa, o próprio jogo formatou o card e mostrou **Save Complete**.
Dois commits completos de 8.650.752 bytes foram registrados. Um processo
novo, sem `--load-state`, iniciou do ELF/ISO, abriu **Load**, listou **Rhodes
Bathhouse** e retomou a cena. O card permaneceu com o mesmo hash.

O mesmo ciclo passou no caminho persistente normal do launcher, previamente
vazio, sem substituir saves existentes. A CLI Rust também verificou inputs,
ELF/runner e iniciou com esse card em Metal: 300 frames, encerramento real
por `frame limit reached`. Esta rodada da CLI não selecionou o save. Os
hashes do runner C17, card persistente e BIOS originais foram reconferidos.

A sobrescrita do slot 1 também passou em cópia isolada do card: confirmação
original, Save Complete, um commit completo e novo carregamento pelo menu,
sem snapshot. O jogo listou o tempo atualizado de 0:09:59 para 0:10:07.
O hash da cópia mudou na gravação e permaneceu igual no carregamento;
o card persistente normal não foi alterado. Múltiplos slots e outros pontos
seguem fora desse resultado.

Após o carregamento pelo menu, passaram o gancho, as plataformas, o portão,
o combate com ataques/magia, a escada e a sequência do pé do Colosso. A
escalada seguinte foi iniciada, sem chegar à segunda luta. As tentativas de
alinhar a rota não demonstram um bug de física/colisão. Snapshots privados
ajudaram a navegação; não equivalem a uma campanha contínua concluída.

Uma rodada de controle refez o menu Load e esse percurso em um processo único,
sem carregar snapshots: 21.811 frames, parada por limite, frame 21.600 idêntico
e os mesmos 107.208.469.263 ciclos da rota assistida. Isso confirma consistência
do percurso até a escalada, sem servir de comparação independente de timing.

Uma execução de 36.001 frames em janela SDL/Metal, sem captura de frames,
durou 601,06 s no banho de Rhodes, parado em defesa. Consumiu todos os
28.800.800 frames PCM: zero underruns, concealment, refill ou write stalls;
fila final zero. Não valida escuta, combate prolongado ou sincronismo de
campanha. A visibilidade não foi confirmada: o Mac estava bloqueado na
tentativa posterior de comparação pela interface.

Foi reutilizado apenas o PCSX2 v2.8.2 já existente. BIOS, configuração e
card de teste receberam cópias privadas; os originais permaneceram intactos.
O Mac bloqueado impediu operar a interface, e o supervisor encerrou o
processo aos 600 s. Isso não prova interoperabilidade do card, imagem ou
timing. O usuário informou que ainda não tem controle substituto.

Uma referência MIT adicional, `exoteric33/ps2-native-recomp`, foi consultada
na revisão `830c7c33f8fc82d23825c019716563602fe5afd9`: licença, README e
fontes selecionados, com atenção a FPU, SIO2 e SPU2. O relato upstream de
campanha concluída não é validação local. A base fixada ainda deixa o reverb
SPU2 sem implementação; a referência traz um caminho de DSP que exige
validação de roteamento, aritmética e estado antes de qualquer adoção.
Nenhum pin/runtime foi trocado ou código dessa referência incorporado.

Um harness privado extraiu a função `mul15` exata do novo SPU2 e usou somas
sintéticas próprias com UBSan: controle 16.384 passou; soma 786.408 com
coeficiente 32.767 acusou overflow assinado. Não demonstra ocorrência em
GoW II nem fidelidade do reverb; impede adotar esse caminho sem validação
aritmética. [Revisão e inventário](additional-upstreams.md).

Evidência sanitizada em [gow2-save-cycle.json](evidence/gow2-save-cycle.json).
Logs, cards, BIOS, capturas e snapshots permanecem ignorados em `.work/`.
O primeiro ciclo de save está fechado; M3 continua aberto pelos critérios
restantes de [gow2-m3.md](gow2-m3.md) e [master-plan.md](master-plan.md).

### Download do scanner na CI — 9/11

No head `b970065`, a CI de push passou; a de PR passou em Rust/CLI e higiene,
mas duas tentativas falharam antes da varredura: HTTP 504 repetido ao baixar
Gitleaks 8.30.1 pelo link de release. O mesmo arquivo pela API oficial
conferiu com o SHA-256 fixado pelo SDK. A CI agora prepara essa ferramenta
no diretório temporário do job, exige igualdade com o pin do SDK e roda a
varredura completa com fetch implícito desativado. Nenhum check foi removido
ou convertido em sucesso. O bloco de preparação exato passou localmente
com o Python já usado pelo projeto; o binário Linux não foi executado no Mac.
Runtime, PCSX2 e instalações globais permanecem inalterados.

### Escuta confirmada e saves entre runtimes — 9/11

O usuário confirmou áudio limpo nas cinematics e na tela em uma sessão nova
do runner C17, sem captura de frames. O processo encerrou por `window closed`
no frame 11.772, 57.865.839.089 ciclos, exit 0. Foram escritos e consumidos
9.414.912 frames PCM, sem underruns, concealment, refills ou write stalls,
com fila final zero. Essa escuta é separada da rodada ambiente de dez minutos;
não certifica combate prolongado, filme inteiro ou sincronismo da campanha.

Após o desbloqueio manual do Mac, o PCSX2 v2.8.2 instalado carregou a cópia
do save nativo Rhodes Bathhouse / Normal / 0:09:59 e retomou gameplay.
O próprio jogo gravou o segundo slot vazio nessa cópia, mostrando Save
Complete. Em processos nativos novos, sem snapshot, o segundo slot (0:14:13)
e o primeiro (0:09:59) carregaram e retomaram gameplay. Os hashes não mudaram
nos carregamentos. O card persistente normal, o runner e a BIOS original
permaneceram intactos; não houve instalação de outro PCSX2.

Os dois testes nativos pararam no limite solicitado de 1.801 frames, com
8.855.238.031 e 8.855.237.769 ciclos respectivamente, exit 0. Uma tentativa
anterior moveu do slot 2 lembrado para o slot 3 vazio: foi descartada como
seleção incorreta, não falha de armazenamento. No perfil privado da referência,
teclas diferentes para D-pad e stick eliminaram uma seleção dupla de menu;
nenhum código do produto ou do jogo mudou.

Capturas internas da referência usaram Software 512×448, 1×. O calendário
do mesmo slot 1 difere nove horas; as configurações regionais BIOS/HLE ainda
não foram alinhadas, e a causa não foi estabelecida. A ida e volta valida
dois slots nesse ponto, sem provar equivalência de timing, renderização ou
todo o filesystem.

Um replay por frame no formato do próprio PCSX2 foi preparado para comparar
travessia. O Mac voltou a bloquear antes de abri-lo; não foi executado nem
contado como validação. A sessão da referência foi encerrada pelo supervisor
ao atingir 1.800 s; esse prazo não é um resultado de gameplay. Continuação
da comparação aguarda desbloqueio manual. [Evidência sanitizada](evidence/gow2-save-cycle.json)
e [critérios M3 restantes](gow2-m3.md).

### Escalada concluída e segunda luta alcançada — 9/11

O snapshot de controle no frame 21.810 foi retomado com o mesmo C17.
Direção e saltos normais completaram a escalada; o jogo apresentou e iniciou
a segunda luta do Colosso. Gancho, tutorial de magia, Poseidon's Rage e
ataques do chefe executaram. Ajustar o momento de soltar o gancho permitiu
atravessar para a outra plataforma. Uma tentativa anterior terminou em
queda e You Are Dead; não foi contada como sucesso nem atribuída ao runtime.

Nove rodadas Metal 1× terminaram pelo limite de frames solicitado, exit 0.
Usaram snapshots e captura interna, sem escuta ou benchmark. Uma tentativa
sem adaptador WebGPU caiu em software e atingiu timeout de 50 s; o helper
encerrou/recolheu o grupo, mas não registrou o código final do runner.
Essa tentativa ficou excluída. A repetição dos mesmos comandos com acesso
nativo ao Metal concluiu; nenhum código foi alterado.

A luta, o próximo save point e o controle contínuo sem snapshots desta
extensão ainda faltam. A rodada contínua anterior cobre somente o caminho
até a parede. O replay independente no PCSX2 continua preparado, sem execução,
aguardando desbloqueio manual. [Evidência e limites](gow2-m3.md).

### Replay independente executado — 9/11

Após novo desbloqueio informado pelo usuário, o PCSX2 v2.8.2 existente aceitou
o arquivo de input próprio no formato 1, extensão `.p2m2`, com 361 frames
declarados. O reader registrou versão, autor, jogo e frame interno inicial
76.014; a reprodução pausou automaticamente ao fim. A mesma sequência
esquerda/salto/R1/salto chegou à plataforma oposta no banho de Rhodes na
referência e no nativo. A extensão `.p2m` inicial foi recusada pelo seletor;
usar a extensão exigida pela versão instalada resolveu a seleção.

A captura final exigiu retomar um VSYNC após o replay; o arquivo estendido
pelo modo de gravação foi arquivado e a entrada original restaurada. Estados
iniciais e clocks não foram alinhados numericamente, portanto o resultado é
qualitativo e não certifica timing ou imagem do mesmo frame. A referência
encerrou normalmente pela interface, exit 0, após 448,08 s de sessão.
Nenhum outro PCSX2 foi instalado e nenhum código mudou.
[Protocolo e limites](differential-testing.md).

A conferência após os encerramentos encontrou oito bytes alterados no card
privado da referência, em `0x210..0x217`: o fonte da versão instalada grava
ali seu checksum. Os demais bytes coincidiram com a cópia durante a sessão.
O arquivo raw completo, sem mascarar bytes, carregou o slot 2 em processo
nativo novo; gameplay e captura final coincidiram com o carregamento anterior.
Parada em 1.801 frames, 8.855.238.031 ciclos, exit 0. A leitura nativa manteve
o hash; card normal e BIOS/MEC/NVM originais ficaram intactos.
[Detalhes e fonte primária](memory-cards.md).

Por fim, a rota inteira do menu Load até a segunda luta foi repetida em
processo novo, sem restaurar snapshots: 25.711 frames, Metal 1×, parada pelo
limite, 126.377.764.712 ciclos, exit 0. O frame 25.200 coincidiu byte a byte
com a rota assistida, e os ciclos finais foram iguais. Foram 219,48 s de
parede com captura; não é benchmark nem referência independente de timing.
A conclusão da luta, o próximo save point e a campanha continuam pendentes.

### Segunda luta concluída e segundo save point — 9/11

O C17 concluiu as duas finalizações da segunda luta e a fuga com L1/R1,
executou a cinematic seguinte e carregou Rhodes Palace. Comandos normais
abriram a porta e alcançaram o altar; a subida exigiu alinhar o salto ao vão
entre os corrimãos. Tentativas fora desse alinhamento ficaram registradas
como navegação, sem diagnóstico de falha de física. Nenhum código ou pin mudou.

Um processo novo repetiu Load → segunda luta concluída → entrada do Palácio
sem snapshots: 42.681 frames, 209.788.868.562 ciclos, Metal 1×, exit 0 e
parada pelo limite. Os ciclos coincidiram com a rota assistida. Continuações
de dois frames dos estados finais produziram imagens byte a byte idênticas
nos frames 42.681/42.682. Os 397,49 s com captura não são benchmark ou
comparação independente de timing; não houve nova escuta de áudio.

O próprio jogo gravou Rhodes Palace no slot 2 vazio da cópia privada, mostrou
Save Complete e um boot novo sem quick state carregou o ponto pelo menu:
Spartan (Normal), 0:23:25. Outro boot novo retomou o slot 1 Rhodes Bathhouse,
0:09:59. O card manteve seu hash nos dois carregamentos, e o card persistente
normal continuou intacto. O segundo ciclo salvar → fechar → reabrir → carregar
passou; não equivale à campanha completa.

Dois diagnósticos SIO2 confirmaram pressão FF em L2 e sticks neutros; centrar
explicitamente o stick direito não mudou a captura final. Magias antes
perdidas correspondiam ao momento de recuperação/animação e ao uso de Círculo
fora da magia, sem necessidade de mudar mapeamento.

O replay maior de 27.451 frames foi preparado para o PCSX2 v2.8.2 instalado,
mas o Mac bloqueado impediu abri-lo. Não começou; o supervisor encerrou por
parada solicitada aos 154,70 s, exit 0. Isso não valida gameplay. M3 permanece
aberto: controle substituto, timing independente, fidelidade em movimento,
sessões longas, reverb SPU2 e campanha continuam pendentes.
[Evidência sanitizada](evidence/gow2-save-cycle.json), [escopo M3](gow2-m3.md).

### Consolidação M3 e início de M4 — 10/11

A rota de Rhodes Palace passou pelo puzzle das duas placas de pressão,
elevador, olho do Colosso, cinematic de Zeus, subida, passarela e janela
até a entrada das vigas de Eastern Ramparts. Em um boot novo, sem snapshots,
35.421 frames encerraram em 174.104.558.266 ciclos, Metal 1×, limite de frames,
exit 0. A captura 35.400 e os ciclos finais coincidiram com a rota assistida;
o card ficou intacto. As tentativas de equilíbrio/quedas e combate inferior
foram registradas; terceiro save ainda não alcançado. Não houve patch do jogo.

O PCSX2 v2.8.2 existente processou o replay de 27.451 frames: pausa automática
final e modo de gravação constam do log. Capturas durante o replay mostraram
gameplay; não houve captura final ou alinhamento numérico. A sessão encerrou
aos 900,49 s pelo prazo do supervisor, exit 0. O arquivo ganhou 36 bytes após
o prefixo original intacto. [Escopo M3](gow2-m3.md).

Por pedido do usuário, M4 começou mantendo a homologação integral de M3 aberta.
O usuário continua sem controle substituto. A CLI Rust agora reproduz a
preparação separada de GoW I: base PS2Recomp/KIexster fixada, 40 patches em
ordem, fonte GS upstream inalterado e probe Mach-O ARM64. O próprio contexto
falhou com `EGL unavailable (libEGL.so.1)`; o Mac retornou OpenGL 4.1/GLSL 4.10,
enquanto o backend exige GLSL 4.30. O comando retorna erro e grava relatório,
sem criar receipt de build do jogo. A ISO SCUS_973.99 foi inspecionada somente
para leitura; não houve geração de código comercial. [Gate M4](gow1-m4.md).

Checks normais e nativos passaram, incluindo onze testes Rust, quatorze
Python, regressões EE/VU e a integração sintética com comparação real Metal.
Os saves e o runner C17 de GoW II não foram alterados.

### GoW I na base comum — direção corrigida em 10/11

O usuário esclareceu que GoW I deve reutilizar PS2 Web Recomp → wgpu → Metal,
a mesma base de GoW II. O manifest passou a usar o adaptador já existente;
`probe-runtime`, seu módulo e os pins de build PS2Recomp/KIexster foram
retirados. A evidência anterior permanece histórica, sem importar ABI,
renderer, overrides ou código gerado da outra referência.

O primeiro build gerou 103 unidades EE e 316 entradas VU. Após 167 capturas
adicionais, `compile-vu gow1` ampliou para 500 entradas, com 99 destinos de
salto. O runner ARM64 final tem 137 unidades C++. Um boot novo de 9.001
frames encerrou pelo limite em 44.244.916.327 ciclos, exit 0, Metal 1×;
menu, cinematic e gameplay inicial no navio foram conferidos nas capturas.
O estado privado de 9.000 retomou por dois frames para inspeção. Não houve
patch ou reconstrução da lógica do jogo. As falhas iniciais do harness e
a execução sem GPU foram registradas e excluídas das alegações visuais.

A CLI verificou e iniciou GoW I por dois frames. Dez testes Rust, quatorze
Python, fmt e Clippy passaram. O executável C17 e o card normal de GoW II
mantiveram seus hashes. A pedido do usuário, uma janela GoW I foi aberta
sem captura, com áudio e input ao vivo. Escuta, saves reais, controle físico,
desempenho sustentado, timing, fidelidade e campanha continuam pendentes.
[Resultado e limites](gow1-m4.md), [evidência](evidence/gow1-shared-runtime.json).

### Fechamento funcional M4, C18 e manutenção — 10/11/2026

M4 fecha o escopo original de integração funcional inicial: GoW I ARM64,
menu, cinematic e gameplay no navio pela base PS2 Web Recomp compartilhada.
O pedido posterior do usuário substituiu a referência KIexster prevista
inicialmente. Os onze critérios completos permanecem na matriz por jogo;
áudio prolongado, saves reais de GoW I, input físico, timing e campanha
não foram promovidos a concluídos. [Próximos marcos M5–M7](master-plan.md).

A linha horizontal na queda de Kratos era tearing de apresentação. O Metal
anuncia FIFO e Immediate; a base selecionava Immediate. C18 prefere Mailbox
anunciado ou FIFO, no renderer existente. Três falhas reproduzidas na base,
seis seleções corrigidas e quinze aquisições passaram com GPU real. A revisão
corrigiu liberação de recursos entre casos; o teste final também passou.
Oito imagens 640×480 permaneceram idênticas e ambos os controles encerraram
em 3.540 frames / 17.402.911.353 ciclos pelo limite. Janela de 1.200 frames:
20,52 s, todo o PCM consumido, zero faltas. O usuário confirmou que a linha
sumiu; a sessão normal posterior encerrou com exit 0.

PCSX2 v2.8.2 já instalado reproduziu 210 campos GS, com um campo mantido,
em Software/1×. Captura de UI foi qualitativa; F8 não gravou PNG interno.
Não é boot independente nem validação IPU. Nenhuma instalação adicional.
[C18 e limites](gs-vsync.md), [evidência](evidence/gs-vsync.json).

Os dois runners canônicos receberam C18. GoW I preservou tamanho/mtime dos
137 pares EE/VU. GoW II manteve 157 fontes e tamanhos dos objetos, mas o log
tem 19 recompilações e 74 objetos mudaram de mtime frente ao inventário.
A causa da diferença não foi estabelecida. A coleta completa de hashes dos
objetos foi interrompida (exit 143) e não conta como verificação concluída.
Hashes atuais e limites estão em [notas nativas](RUNTIME_NOTES.md).

As quatro branches antigas foram preservadas em bundle privado verificado.
A árvore de `main` após PR #3 coincide com a antiga branch consolidada;
as demais branches são ancestrais dela. O PR #1 foi fechado como substituído;
C13 continua retirado. O novo guia PT/EN organiza o mapa do código, caches,
revisão e manutenção recuperável, sem criar novos subsistemas.
[Guia](development.md), [registro de manutenção](evidence/maintenance-2026-11-10.json).

A limpeza moveu à Lixeira quatro checkouts de referência limpos, 31 builds
sintéticos antigos e um build GoW I falho/inativo: 36 itens, cerca de
1.154,78 MiB alocados. Destino verificado; não é espaço liberado no disco.
Saves, builds ativos/aquecidos, ferramentas e evidências comerciais ficaram
preservados. Uma cópia auxiliar de metadados lenta foi interrompida (130);
os originais completos foram mantidos na árvore retirada, e a cópia parcial
também foi à Lixeira. Check normal/nativo final passou: dez testes Rust,
quatorze Python, snapshots, fmt/Clippy, regressões EE/VU e fixture integrada.
A regressão de superfície final Metal passou após a revisão.

Ao conferir o log final da sessão normal GoW I, a parada foi `window closed`
em 3.990 frames / 19.614.838.886 ciclos. Os 3.188.384 frames PCM escritos
foram consumidos, mas houve um underrun, 44.576 frames de concealment e
43 callbacks de refill. O resultado sem faltas pertence ao controle curto
de 1.200 frames; a sessão normal mantém áudio GoW I como pendência M5/M6.

Revisão independente final aprovada sem bloqueios: código, escopo M4,
PT/EN, logs e hashes conferidos; os 36 caminhos foram verificados na Lixeira.
As refs remotas antigas estão ausentes e `fetch --prune` retirou o tracking
remanescente. `repo_check.py` passou nos 197 arquivos publicáveis. O hash do
card normal GoW II continua igual ao anterior; GoW I ainda não tem card real.
