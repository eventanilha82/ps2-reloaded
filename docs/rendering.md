# Renderização

**Português (Brasil)** · [English](en/rendering.md)

O renderer é o GS do PS2 Web Recomp, com adaptações gerais de PS2 Reloaded.
CPU e shaders WGSL preservam o pipeline existente. O objetivo é reproduzir
as regras do GS em 1× antes de ampliar resolução; assets e código do jogo
permanecem originais.

## Sessão GS e snapshots AOT

C41 define uma fronteira pequena entre o host AOT e o GS reutilizado.
`AotSession` recebe os mesmos caminhos GIF, FIFO e 19 registradores privilegiados;
o frontend continua interpretando comandos, mantendo caches e decidindo os
desenhos. O host conserva contexto wgpu, ImGui, serviços GS, janela e áudio.
A sessão é única por processo, pertence a uma thread e permite handoff após
uma drenagem explícita. Não há outro compilador ou ABI de CPU guest.

O snapshot mantém `Freeze/Defrost` da revisão fixada. Um envelope com até
16 MiB de payload nativo identifica formato, revisão GS, versão 9 do core, escala,
campo, frame, estatísticas e registradores; XXH3 detecta corrupção acidental.
Comprimento exato, identidade, campos e checksum são conferidos antes de
mutar o GS. O payload original continua opaco; não é um parser para estados
arbitrários hostis nem um formato de intercâmbio com o PCSX2 completo.

A versão 9 salva o cursor de leitura FIFO e omite seu buffer. Restaurá-la após
outra leitura pode devolver pixels do buffer novo. A sessão recusa save/load
com leitura cached pendente, inclusive antes do primeiro qword. A validação
usa apenas o layout e a revisão fixados; não reconstrói dados a partir da VRAM.
A leitura corrente continua intacta após a recusa. C56 acrescenta os targets
e C57 conserva vértices pendentes no GS/Metal. Histórico de entrelaçamento
e invariância de Flush mantêm critérios próprios de aceitação. O teste GIF
parcial de C41 salva o pacote AD antes de seus vértices.

As fixtures próprias em 1×/2×/4× comparam VRAM/FIFO e composição contra o Metal
direto e padrões analíticos, exercitam intercalação de caminhos, estado inválido,
deduplicação de frames, handoff e disputa pelo frontend global. Os controles
sem guard FIFO e sem comandos de scissor falham; o controle sem Defrost aborta
antes da conclusão e permanece classificado como incompleto. A grande contagem
de verificações inclui comparação byte a byte de estados, além de pixels.

A integração conserva as 57 capturas 2× e os comandos GS do conjunto anterior.
A cobertura original de estados/CPU/RAM fica em [C41](evidence/gs-wgpu-aot-session.json);
o histórico de dimensões abaixo corrige a diferença isolada no restore GoW I.
C56 amplia a retenção dos targets no GS/Metal; estado completo de jogos,
FPS/áudio e outras plataformas mantêm critérios de aceitação próprios.

## Alinhamento na fronteira GIF

O runtime pode entregar payloads VIF DIRECT em um endereço alinhado a
quatro bytes. O GS original usa leituras SIMD que exigem 16 bytes.
`AotSession::transfer` aceita qwords completos sem impor esse alinhamento
ao chamador: entradas desalinhadas passam por um buffer de elementos
alinhados em 16 bytes, reutilizado pela sessão. Entradas já alinhadas seguem
diretamente ao frontend.

A cópia acontece depois das validações de caminho/tamanho, sob o mesmo
mutex e owner, e preserva bytes, ordem e contagens. O scratch não participa
do estado serializado. A regressão cobre os três caminhos, todos os offsets
0–15 e pacotes inteiros/divididos, com RGBA variável no payload e FIFO
inteiro literal. [Contrato e escopo](evidence/gs-transfer-alignment.json).

## Histórico de dimensões nos snapshots

O cache do GS guarda dimensões nativas por BP/BW/PSM, em ordem MRU e com idade
de expiração. Mesmo com VRAM e comandos iguais, perder essa informação pode
recriar uma textura com outra altura; a normalização das coordenadas muda e
pode alterar os pixels. C44 transporta esse histórico já calculado pelo GS.
A política de criação, expansão e expiração continua no frontend original.

O envelope GS formato 2 acrescenta até 65.534 registros de 16 bytes em little
endian: chave, largura, altura e idade. Comprimento, campos e duplicatas são
validados antes da mutação; a restauração ocorre depois do `Defrost`, que limpa
o cache. A captura conserva MRU/idade sem chamar os getters que os modificam.
O formato 1 continua legível, com o histórico ausente. Isso preserva a leitura
dos arquivos antigos, incluindo suas limitações de imagem.

A fixture própria confere MRU, expiração, recusas e as dimensões dos targets
realmente criados após um GIF. O controle no mesmo binário omite somente o
histórico e detecta a criação fria. Nos testes C44 de GoW I 1×, 107 imagens
amostradas após o load e o estado GS final coincidem com a execução contínua.
GoW II mantém o estado GS final igual, mas o primeiro frame retomado conserva
519 pixels diferentes, com delta máximo 1. No formato 2, histórico de pixels
GPU, entrelaçamento e primitivas incompletas ficam fora do contrato.
[Evidência e limites C44](evidence/gs-target-history.json).

Dimensões nativas e pixels ampliados têm contratos diferentes. O Freeze grava
VRAM nativa; recriar um target a partir dela perde as amostras extras da GPU.
A referência Metal da fixture conserva a mesma lista tipada de dimensões,
MRU e idade, usando Freeze/Defrost diretamente, sem o codec `AotSession`.
O controle `--strict-upscaled-rta-history` continua expondo a perda no Freeze
cru da referência e no GS/wgpu formato 2. O GS/Metal formato 3 exige os 96
históricos sem diferenças no gate normal. Alinhar dados da referência, por
si só, não é uma melhoria do renderer.

No controle GoW II, o device Metal original dentro da nossa sessão reproduz
a diferença do primeiro frame após o load em 1× e 2×. Limpar o cache associado
a targets, preservando as dimensões, também reproduz o efeito em 1× sem load;
limpar só fontes não o reproduz nas amostras. Essa intervenção inclui fontes,
paletas e Z temporário; não isola um único campo. O controle não executa o
gerenciador de estados do aplicativo PCSX2 completo. As diferenças entre os
devices e os limites de amostragem permanecem na
[evidência da referência](evidence/gs-state-reference.json).

## Estado físico dos targets GS/Metal

C56 conserva o `Freeze/Defrost` original e acrescenta o que a VRAM nativa
não representa: pixels físicos dos targets, metadados de cache, épocas de
desenho/transferência, transferências recentes e os quatro cursores GIF
expandidos. O envelope GS/Metal formato 3 usa as APIs originais de criação,
upload e download. Não altera a política do cache nem os comandos dos jogos.
A [prova causal anterior](evidence/gs-target-pixels.json) separa a perda de
subpixels da perda de metadados.

Cor usa RGBA8; profundidade f32 e stencil u8 passam por cópias dos aspectos
Metal, sem conversão por shader. O codec mantém ordem MRU, idade, regiões
válidas/sujas, canais e representação de alfa. Após upload, o target fica
`Dirty`, para que o próximo passe parcial carregue seu conteúdo. Épocas e
transferências preservam as decisões de validade do frontend. Os campos GIF
expandidos são vinculados ao trailer do Freeze v9: um caminho ocioso pode
ter metadados que `SetTag` não reconstitui quando `NLOOP` é zero.

Registros tipados em little endian e frames Zstd de nível 1 têm limites
explícitos: 256 targets, 512 MiB de pixels brutos, 65.536 regiões sujas e
65.536 transferências. O envelope nativo Metal/Vulkan/D3D12 admite até 576 MiB; o payload do
Freeze continua limitado a 16 MiB. Geometria, formatos, cursores, comprimentos,
compressão e vínculo GIF são conferidos antes de `Defrost`. Falha de alocação
GPU posterior não tem garantia de rollback transacional. Readbacks e esperas
ocorrem na fronteira de estado, sem nova espera por frame normal.

No D3D12, a ponte copia os subresources R32 e R8 do target nativo
`R32G8X24_TYPELESS` ou `D32_FLOAT_S8X24_UINT`, conforme a capacidade original.
`GetCopyableFootprints` fornece offsets e strides;
linhas/padding ficam no staging, e o codec recebe somente f32 e u8 originais.
O device mantém transições, submissão e invalidação de bindings. Esperas
adicionais ficam nas fronteiras de snapshot. O envelope `PS2D1201` aceita
somente formato 5 e recusa estados de outro backend antes do restore.

GS/Metal formato 5 mantém esse transporte e lê 1/2/3/4 com seus dados ausentes.
GS/wgpu continua no formato 2. O envelope da máquina usa v26/v27 conforme
o mixer e lê v12/v16 ou v13/v17 legados; o [codec EE](architecture.md#snapshots-e-threads-ee)
conserva campos de threads e histórico ACC. Intercâmbio com o aplicativo PCSX2 e histórico de
entrelaçamento continuam fora do aceite.

O gate compara a sessão retomada com o Metal original contínuo, sem load
no oráculo. Inclui 96 históricos em 1×/2×/4×, planos físicos em 1×/2×/3×/4×/8×,
passe parcial e corrupção com checksum recalculado. Retirar somente o vínculo
GIF faz falhar os quatro controles correspondentes. Um target 4096×2048 gera
um envelope de 37.750.575 bytes e restaura todos os pixels; é teste de
capacidade, sem medição de 4K/FPS.

Nos intervalos finitos 2× dos dois GoWs, 61/61 imagens após o corte, snapshot
final inteiro, ciclos EE e sufixo PCM coincidem com a execução contínua,
incluindo o primeiro frame. O PCM é anterior ao transporte SDL; escuta,
AV sync, cenas prolongadas e timing independente mantêm critérios próprios.
[Implementação, controles e limites](evidence/gs-metal-target-state.json).

## Primitivas pendentes nos snapshots

C57 acrescenta ao envelope GS4 os vértices ainda em montagem, os cursores
`head/next`, o contador e os quatro slots XY, a cabeça do fan e o marcador
de troca de buffer. A API de dados em `GSState.h` conserva a montagem e o
raster originais. `next` pode ultrapassar a contagem armazenada após um
flush de fan; o contador XY usa módulo quatro no núcleo, sem ser normalizado.

O codec little endian limita a lista a 1.048.576 vértices de 32 bytes,
vincula PRIM ao payload original e valida comprimentos/cursores antes de
`Defrost`. O checksum fica fora do leitor de payload. A alocação reaproveita
o crescimento nativo dos buffers. GS1/2/3 continuam legíveis sem inventar
vértices ausentes; GS/wgpu conserva seu formato anterior.

A comparação de transporte usa o GS original após a mesma fronteira de save.
Na avaliação C57, a comparação estrita entre salvar e executar sem salvar
falhou em 54 casos próprios de listas de linhas. C66 passa no conjunto estrito
nativo; o diagnóstico RTA ampliado da referência Metal bruta conserva
95.876 diferenças. Os replays dos dois GoWs preservam imagens/estado/PCM em
2×; isso não fecha fidelidade geral ou timing.
[Dados, controles e limites](evidence/gs-primitive-state.json).

O componente do ZIP `5e4574b` repete a invariância de Flush e as leituras
de VRAM na GPU do Mac. Os estados sintéticos em 1× e 4× restauram os
targets e produzem a mesma continuação byte a byte em processos novos.
O teste RTA ampliado registra as 95.876 diferenças no `Freeze` bruto em
2× e 4× e igualdade nos 96 casos da sessão AOT.
[C1003](evidence/metal-delivery-component-gates-c1003.json).

O controle de `Freeze` sem `Flush` isola essa fronteira de desenho, mas não
restaura um lote pendente. A sessão também faz Flush antes de chamar Freeze.
Evitar ambos exigiria um contrato adicional para índices, ambientes, ordem
dos buffers e payloads de transferência; remover a chamada não completa GS4.
O serializer original ainda atualiza a representação das tags GIF, portanto
o controle não prova uma captura sem mutações.
[Prova e limites](evidence/gs-freeze-boundary.json).

## Histórico de frames ociosos nos snapshots

O GS decide se envelhece o cache comparando os contadores atuais de desenho
e transferência com os observados no VSync anterior. Restaurar apenas os
contadores atuais perde essa relação: o primeiro frame pode ser considerado
ativo sem nova operação e incrementar indevidamente a idade do cache.

GS5 conserva `m_last_draw_n` e `m_last_transfer_n` por uma API de dados em
`GSRenderer.h`, sem novos campos de instância na classe. Os dois `u64` little endian
ficam depois das primitivas e antes dos targets; checksum, limites e
validação do envelope GS precedem `Defrost`. O build Rust vincula receita,
header e consumidores à mesma árvore ativa. A lógica original de desenho,
detecção de ociosidade e envelhecimento continua sendo usada.

Metal lê GS1–4 e Vulkan lê GS4; esses arquivos não contêm os dois campos e
conservam seu limite de histórico. Novas gravações usam GS5. GS/wgpu mantém
GS2, e as famílias externas da máquina permanecem iguais.

A regressão separa desenho de upload IMAGE e omite um campo de cada vez;
o controle reproduz o incremento extra e a restauração recupera o estado
inteiro. Há controles em Metal 1×/2×/4×, Vulkan por software e retomadas
curtas dos dois GoWs em 2×. São testes finitos de transporte; áudio/janela,
FPS, entrelaçamento, campanhas e fidelidade geral mantêm aceite próprio.
[Evidência C71](evidence/gs-idle-frame-history.json).

## Readback pontual e centros de texel

C58 torna explícita a amostra usada na conversão de um target ampliado para
VRAM nativa. O centro do pixel lógico `x` corresponde a `N × (x + ½)`;
a amostra escolhida fica no texel físico `N × x + floor(N/2)`.
Em escalas pares, essa coordenada cai entre dois centros de texel.
O erro de interpolação pode então mudar a seleção conforme o tamanho do
recorte de download, mesmo com a mesma textura.

O passe pontual existente recebe um deslocamento de meio texel físico
nessas escalas. Escalas ímpares já chegam ao centro; escalas fracionárias
conservam o comportamento anterior. O ajuste depende da escala e das
dimensões físicas do target, sem alterar os formatos de estado.

A fixture escreve padrões próprios em RGBA8 e profundidade f32, passa pelos
readbacks RGBA32/Z32 originais e confere a fase escolhida e os pixels externos
ao recorte em 1×–8×. Os replays 2× dos dois GoWs preservam as 61 imagens
pós-load, o estado final e o PCM frente à execução contínua do mesmo build.
A VRAM reconstruída pode mudar quando a leitura anterior escolhia outra fase;
formato de estado preservado não implica igualdade de bytes entre versões. Outros formatos, fidelidade ampliada e
desempenho sustentado mantêm critérios próprios.
[Contrato, dados e limites C58](evidence/gs-readback-center.json).

A regressão também cobre leitura direta de CT32/24/16/16S e
Z32/24/16/16S em 1×–4×. Entradas físicas conhecidas conferem RGB5A1,
inteiros Z exatamente representáveis em f32, preservação do byte alto em
24 bits e toda a VRAM fora do recorte. Os 576 recortes RGBA32/Z32 em
1×–8× permanecem; a extensão acrescenta 768 recortes.

Esse teste usa `valid` completo, `dirty` vazio e RTA desativado, com BW1 e
leitura integral antes dos recortes. A colocação esperada reutiliza os
endereços escalares do GS; não é uma referência independente do swizzle
físico do PS2. Crescimento, uploads pendentes, aliases, valores Z gerais
e cenas mantêm aceite próprio. [Cobertura](evidence/gs-native-readback.json).



## Pixels entregues por upload parcial

Um pacote IMAGE pode entregar apenas parte do retângulo declarado em TRXREG.
Em `FlushWrite`, a invalidação anterior arredondava essa entrega por linhas e
blocos, podendo marcar como CPU pixels que ainda pertencem à GPU. Um upload
de quatro pixels no início de uma linha de oito não autoriza substituir os
outros quatro pela cópia CPU desatualizada.

C64 usa o cursor existente e os bits efetivamente recebidos. A região entregue
é dividida em até três retângulos: restante da primeira linha, linhas completas
e prefixo final. Todos são invalidados antes de chamar uma vez o swizzler
original. O histórico de preload continua sendo uma dica conservadora.

A precisão exige pixels completos, destino capturado compatível com o despacho
atual (`DBP/DBW/DPSM`), direção admitida e coordenadas sem wrap em 2048. Em 4 bits,
largura e fase relativa do cursor precisam ser pares. Fora desse domínio,
mantém-se a invalidação anterior; mudanças apenas nos campos de origem do
BITBLTBUF não alteram o destino EE→GS.

`--upload-spans-only` confere os campos lógicos CPU de 13 formatos por um ledger
escalar independente, incluindo fragmentação e continuação. A parte física usa
CT32: imagem RGBA inteira, pixels CPU/GPU distintos, cinco sequências e escalas
1×/2×/3×/4×. A reversão detecta perda fora da entrega. Esse conjunto não certifica
aliases, todos os formatos físicos, campanhas ou desempenho.
[Receita, controles e limites C64](evidence/gs-upload-spans.json).

## União exata de regiões sujas

Um registro sujo representa uma região CPU ainda pendente de upload. Ele pode
ultrapassar `m_valid`, por exemplo quando a CPU escreve antes de o target
crescer. A decisão de unir registros precisa usar os mesmos retângulos que
serão unidos: recortá-los antes pode transformar uma região externa numa
borda vazia e criar uma adjacência falsa.

C63 compara os retângulos fornecidos em `AddDirtyRectTarget`. Mantém os
testes existentes de alinhamento, contato e contenção; o resultado representa
a união exata. Escritas em `y60..63` e `y66..69` ficam separadas, preservando
os pixels `y64..65`. Formato, largura, canais e ordem continuam nos registros.

O teste interno `--dirty-union-only` confere 14 pares, duas ordens e três
regiões válidas contra pertencimento escalar por pixel. Inclui gaps nos dois
eixos, regiões externas, contato, contenção e sobreposição em L. A reversão
das duas linhas é detectada. Esse contrato geométrico não homologa aliases,
filtragem, Flush, fidelidade completa ou FPS.
[Receita, controles e limites C63](evidence/gs-dirty-union.json).

## Clear ColorClip no Metal

ColorClip acumula RGB em um target RGBA16Unorm antes de aplicar o retorno ao
intervalo de oito bits. Um clear adiado precisa entrar nessa representação
como RGB/65535 e alfa/255. Em `GSVector4::cxpr`, literais inteiros selecionam
armazenamento inteiro; usá-los como divisores float satura a entrada.

C65 seleciona a sobrecarga float na receita do device Metal. Conserva a
fórmula, os shaders e a API do GS. A regressão usa a cobertura original de
dois triângulos para calcular Cs+Cd módulo 256 e conferir o alfa mascarado,
comparando clear adiado com a mesma cor materializada em 1×–4×. O include
participa da identidade de build. Fidelidade geral mantém critérios próprios.
[Receita, controles e limites C65](evidence/gs-metal-colorclip-clear.json).

## Inicialização dos índices no Metal

O GS/Metal preenche o buffer de índices de expansão por blit e o usa nos
desenhos indexados seguintes. Na revisão fixada, o recurso é `Untracked` e
essa escrita não publica uma dependência para o primeiro consumidor. C62
marca esse buffer como `Tracked`: o Metal passa a ordenar a dependência GPU
entre a inicialização e a leitura, conservando a geração dos índices e os
shaders. A mudança não acrescenta espera da CPU.
[Sincronização de recursos no Metal](https://developer.apple.com/documentation/metal/resource-synchronization).

A receita confere preimage/resultado; o original permanece intacto e Rust
seleciona uma nova árvore/cache. A fixture `--metal-init-only` confere os
4.096 pixels da primeira cópia indexada. O alvo opcional
`ps2_reloaded_gs_metal_init_checks`, fora do build padrão, acrescenta uma
cadeia de cópias GPU antes da inicialização: seis reversões falham e seis
corrigidas passam. Três processos de produção sem essa carga também passam.
C62 altera o rastreamento dos índices; a carga de teste fica no alvo opcional.

Replays 2× dos dois GoWs preservam dez imagens, o WAV inteiro, ciclos e GS4
frente ao C61. Na avaliação C62, o gate estrito anterior manteve a mesma sequência de falhas;
C66 passa no conjunto estrito nativo. A disputa controlada reproduz a assinatura de
uma falha histórica, sem provar sua causa única. Fidelidade geral, foco,
áudio físico e FPS sustentado mantêm critérios próprios.
[Contrato, dados e limites C62](evidence/gs-metal-initialization.json).

Se a enumeração e a busca padrão do Metal não retornam um dispositivo, o
runner encerra a inicialização no quadro zero. As flags do dispositivo já
estão inicializadas para o encerramento. A suíte de ISO própria simula os dois
retornos vazios e verifica o diagnóstico e o código de saída.
[Controle de inicialização C170](evidence/gs-metal-unavailable.json).

## Histórico de layouts nos uploads

O GS agrupa o histórico EE→GS para decidir quais regiões carregar da VRAM.
Agrupar apenas pelo endereço base permite que um upload novo herde o formato
ou a largura do anterior. Um registro descrito como PSMT8H pode então ocultar
um upload CT32 válido do preload.

C61 exige o mesmo destino `DBP/DBW/DPSM` e tipo EE→GS antes de unir retângulos.
Uploads compatíveis mantêm a união; mudanças de layout conservam registros
separados e sua ordem. Os campos de origem host não participam dessa chave.
O retângulo continua sendo uma indicação de preload: sua união não prova
cobertura completa de bytes ou autoridade sobre aliases do cache.

A receita valida fonte e resultado por SHA-256, numa árvore derivada. Rust
inclui o hash dessa árvore na identidade do componente; a mudança de fonte
seleciona outro cache de build e preserva o componente anterior. A regressão
própria usa IMAGE/HWREG, sem device, e também roda no componente real.
C66 amplia a cobertura física e confere Flush no conjunto nativo; filtragem
e interações adicionais mantêm critérios próprios.
[Contrato, controles e limites C61](evidence/gs-upload-history.json).

## Upload filtrado e coerência da VRAM

O cache distingue três domínios: pixels CPU efetivamente recebidos,
conteúdo GPU válido e margem necessária ao filtro. O retângulo declarado
de uma transferência e o alinhamento dos blocos ajudam a localizar dados;
não concedem autoridade sobre campos ainda não escritos.

C66 conserva o conteúdo GPU durante o crescimento do target e prepara as
faixas novas antes das cópias que as consomem. Registros CPU pendentes
acompanham essa operação; uma leitura de margem preserva seus bits por
pixel e formato. O descarte exige que a escrita atual cubra a área e todos
os campos GPU válidos no mesmo layout. `FullRectDirty` continua uma consulta,
sem efeito de descarte.

No device Metal original, `Map()` agenda a cópia do upload. Por isso,
sincronizar a fonte e as margens precede o mapeamento. Um escopo de atualização
impede reentrada no mesmo target; retângulos lógicos e staging alinhado
permanecem separados. A fase afim e os shaders originais são preservados. Deslocar o upload
linear para coincidir com o centro pontual recuperaria valores nativos,
mas deslocaria o campo ampliado; essa alternativa não é usada.

A cobertura física usa limites conservadores `floor(min)`/`ceil(max)`,
recortados ao scissor. Linhas têm um envelope nativo de leitura próprio;
o retângulo original do GS e a geometria não são deslocados. O teste estrito
de Flush passa no conjunto nativo qualificado.

Em uploads H4 elegíveis com nearest, o shader de máscara original atualiza
o nibble recebido e conserva o complemento em cada amostra física. Com
`ForceBilinear`, o fallback original interpola o byte alfa completo; esse
modo tem referência Alpha8 separada e não promete conservar nibbles literais.
O filtro padrão não mudou. A volta à VRAM e a qualidade visual ampliada
mantêm critérios distintos.

A regressão cobre uploads CT32, CT24, H8, H4HL e H4HH sobre targets CT32:
80 cenários em 1×–4×, com payload parcial/completo e crescimento de 64 para
128 linhas. Compara CPU, fonte física, destino do sprite consumidor e FIFO.
Nearest usa composição literal dos campos; o filtro usa fonte e cobertura
conhecidas, sem derivar o esperado dos dirty rects emitidos pelo cache.

| Escrita sobre CT32 | Máscara recebida | Complemento GPU |
|---|---|---|
| CT24 (RGB24) | `0x00ffffff` | Alfa |
| PSMT8H (Alpha8) | `0xff000000` | RGB |

Nesses dois layouts, nearest conserva o complemento por amostra física;
ForceBilinear interpola apenas os canais recebidos pelo shader original.
Entradas CT24 de 96/144 bytes e H8 de 32/48 bytes entregam exatamente 32/48
pixels, sem pixel adicional por padding de IMAGE.
[Cobertura e controles](evidence/gs-layout-fields.json).

O crescimento de targets coloridos CT16 e CT16S tem um teste próprio com
nearest em 1×–4×. Entregas de 32 ou 48 pixels cruzam a fronteira de duas
páginas. O teste também desenha uma faixa de quatro pixels e confere a
preservação fora das duas regiões escritas, inclusive na cauda ainda
pendente da transferência. A cópia para CT32 conserva RGB e codifica
alfa lógico 128 como 255 no target físico. O FIFO do consumidor volta a
entregar 128 no formato lido pelo PS2. [Cobertura e controle de um bit](evidence/gs-ct16-growth.json).

Os replays de boot dos GoWs em 2× preservam imagens amostradas, PCM, ciclos
e GS4 contra C65. Uma rodada no próprio C66 carrega o estado do frame 3000,
salva no 3060 e retoma em processo novo: os 61 frames pós-load, o estado
final inteiro, ciclos e PCM coincidem com a continuação. A fronteira do PCM
é observada no save; uma mudança de comando altera imagens, estado e áudio.
Não há normalização ou busca de alinhamento.

Esse teste de snapshot não acrescenta save points de memory card ou referência
independente de PS2. Retorno FIFO nos jogos, formatos adicionais, aliases,
DATE, feedback, campanhas e desempenho com janela continuam em validação.
[Contrato e limites C66](evidence/gs-target-coherence.json) ·
[Fase do upload](evidence/gs-preload-phase.json) ·
[Fronteira de Flush](evidence/gs-freeze-boundary.json).

## Alfa dos clears RTA no GS experimental

Targets RTA armazenam alfa normalizado por 128 em UNORM8. C43 faz o clear
usar a mesma quantização da escrita TFX: `E = (A × 255 + 64) / 128`, com
divisão inteira, para `A ≤ 128`. Duplicar o byte produzia 188 para `A = 94`,
enquanto o desenho comum gravava 187; na volta à VRAM, parte da imagem
podia virar 95. Isso afetava feedback, blending e restore.

A [receita](../patches/pcsx2-gs-rta-clear.toml) troca uma expressão no
`TryTargetClear` existente. Guards de formato/máscara, Ad, AA1 e shaders
continuam nos seus caminhos. Rust verifica preimage/resultado e prepara
`GSRendererHW.cpp` na [árvore ativa auditada](development.md#build-experimental-do-runner-gs).
O receipt identifica as adaptações; os 2.934 originais permanecem intactos.

Os 256 alfas são comparados entre clear, TFX, RGBA físico e VRAM/restauração
em 1×/2×/4×. O histórico com feedback exige igualdade em 1×.
`ps2_reloaded_gs_aot_checks RESOURCES --strict-upscaled-rta-history` também
exige igualdade dos históricos em 2×/4× e conserva suas falhas conhecidas:
o Freeze não mantém os targets supersampled. O histórico de dimensões C44
tem contrato separado. [Evidência e limites do clear](evidence/gs-rta-clear.json).

## Reutilização de recursos no GS/wgpu

Snapshots temporários de feedback RT/DS usam o pool existente do GS, com
preferência por reutilização e devolução ao mesmo device. A cópia seguinte
encerra o passe anterior antes de sobrescrever a textura; cópias, áreas e
barreiras conservam sua ordem. A otimização reduz alocações de recursos.

Samplers têm um cache limitado a 64 combinações do domínio emitido pelo device:
filtros, wrap e limite de LOD. Os sentinels `Undefined` seguem os defaults da
API fixada: nearest para filtros e clamp para endereços. Outros descritores
seguem a criação comum. Cache e caller conservam referências próprias;
`ClearSamplerCache` libera o cache sem invalidar comandos já gravados.

Fixtures com dois mips distinguem defaults de mip linear nas duas ordens de
uso, incluindo limpeza com desenhos pendentes. Padrões distintos de cor e
profundidade verificam conteúdo e ordem na reutilização antes do readback.
Contadores de recursos medem criação de objetos; FPS, tempo GPU e áudio têm
aceite separado. [Controles e limites](evidence/gs-resource-reuse.json).

## Profundidade Apple no GS/wgpu experimental

O Metal do PCSX2 aplica `BROKEN_SHADER_DEPTH` em GPUs Apple porque as rotas
de interpolação de Z no hardware e no shader diferem. C37 transporta esse
contrato ao GLSL reutilizado: +2⁻³² na conversão de cada vértice, antes da
expansão AA1, e −2⁻³² no fragment antes do floor. Teste GEQUAL/GREATER ou
escrita de Z força a rota por shader, como no device original. A ordem das
operações importa em float; aplicar o bias só no fim do VS é insuficiente.

O contexto consulta o adapter do host e ativa a regra somente em Metal/Apple.
O preparo Rust verifica as duas preimages de vértice, a de fragment e os hashes
finais. Não há alteração de jogo ou correção por tela. Planos de Z próprios,
AA1 com Z variável e controles com partes removidas comparam cor e profundidade
contra o Metal fixado. Replays em 2× usam AOT/cards separados por jogo;
igualdade de comandos não elimina diferenças de pixels restantes nem certifica
FPS/áudio. Os replays não exercitam retorno FIFO; a fixture sintética faz
readbacks reais de cor/profundidade. [Evidência C37](evidence/gs-wgpu-apple-depth.json).

## Leituras inteiras no GS/wgpu

C38 torna explícito o endereço das leituras inteiras de texel. Depois das
regras de wrap/região do GS, cada eixo negativo satura em zero; quando algum
eixo alcança ou ultrapassa a dimensão real do mip 0, o resultado é zero.
A regra reproduz os caminhos Metal comparados no M4. Amostragem filtrada,
conversões de profundidade/cor e os ramos de framebuffer fetch permanecem
nos shaders reutilizados.

O [contrato WebGPU](https://www.w3.org/TR/2026/CRD-WGSL-20261106/#textureload)
permite que um endereço inválido retorne dados de um texel válido. No backend
[Metal do wgpu 29.0.1](https://github.com/gfx-rs/wgpu/blob/v29.0.1/wgpu-hal/src/metal/device.rs),
`image_load` usa `Restrict` com os checks habilitados. Depender desse retorno
implícito alterava uma leitura de profundidade na borda; a diferença depois
entrava no alfa e na composição RGB. O preparo Rust adapta os quatro pontos
de leitura com preimages e hashes exatos, sem editar a fonte upstream.

As fixtures comparam valores próprios, limites superiores, saturação por eixo,
regiões/canais, profundidade nativa/R32F e bypass de framebuffer fetch com o
Metal original. A cobertura finita não certifica todos os casts, overflows,
efeitos ou backends. [Evidência C38](evidence/gs-wgpu-integer-loads.json).

## Cópias de profundidade no GS/wgpu

C39 preserva os bits `f32` ao copiar uma região de profundidade para `R32F`.
A [API WebGPU](https://www.w3.org/TR/webgpu/#validating-gputexelcopytextureinfo)
exige copiar a subresource de profundidade inteira. O device lê essa fonte
para um buffer GPU com linhas alinhadas a 256 bytes; a escrita em `R32F`
seleciona a região por `offset = y × pitch + x × 4`. O exterior do destino
e o clear pendente são preservados, sem passagem pela CPU ou novo shader.

O scratch e a leitura têm o tamanho da fonte, mesmo para uma região pequena.
Solicitações da fonte inteira mantêm suas dimensões e pitch. As fixtures
cobrem regiões, offsets, padding, padrões de Z e guardas com expectativas
próprias e Metal. [Contrato C39](evidence/gs-wgpu-depth-regions.json).

## Coordenadas de linhas no GS/wgpu

C40 mantém a expansão `LineAA1` no sistema de coordenadas do GS/Metal
original. A inversão de Y ocorre na atribuição da posição de saída, após a
expansão; os demais seletores conservam seu caminho. Converter Y durante
o load dos vértices alterava geometria/interpolação de linhas muito curtas.
As fórmulas de AA1, cor e teste de profundidade continuam as reutilizadas.

Duas substituições com preimage e hashes formam a oitava etapa TFX.
Uma grade própria varia direção, fase, Z e cor interpolada constante/gradiente,
com cobertura ligada/desligada e testes Always/GEQUAL. Compara RGBA inteiro
e confere o seed Z bruto antes/depois; não mede o Z interpolado do fragment.
O controle no mesmo binário falha, passa com a adaptação e volta a falhar
ao desativá-la. [Evidência C40](evidence/gs-wgpu-aa1-coordinates.json).

## AA1 e interpolação

AA1 calcula cobertura de linhas e bordas de triângulos. A cobertura usa
alpha de sete bits, com teste de profundidade sem escrita de Z nas bordas;
o interior mantém sua escrita. Textura, Gouraud, fog, scissor, alpha test,
DATE, PABE, FBA e máscaras seguem o pipeline existente.

A implementação usa geometria própria em `native/aa1_geometry.hpp` e um
pipeline WGSL AA1 que conserva a ordem dos lotes. A interpolação por
diferenças conserva atributos constantes; fog usa pesos 256−f e f.
O shader comum recebe as mesmas correções de atributos/fog. Não há seleção
por jogo, ícone, frame ou coordenadas de tutorial.

## Amostragem de texturas

O filtro usa pesos fracionários de quatro bits e truncamento por eixo,
em vez de interpolação float com arredondamento apenas ao final. CPU e os
dois samplers WGSL aplicam a mesma regra, preservando cores/alpha constantes.
Isso melhora o texto texturizado sem trocar a fonte ou acrescentar um filtro
de apresentação. Precisão de sampler e AA1 resolvem mecanismos diferentes.

## Composição PCRTC

O scanout descreve os dois circuitos DISPLAY/DISPFB, formatos, offsets,
retângulos e magnificação. PMODE determina a seleção/mistura; MMOD, ALP,
SLBG e BGCOLOR capturado pertencem ao mesmo descritor. Captura e apresentação
usam a imagem composta, incluindo ambos os circuitos quando ativos.

## Superfície e VSync

Timeout/Occluded preservam a superfície e submetem o trabalho pendente.
Outdated/Lost/Error solicitam reconfiguração da superfície.
A política prefere Mailbox anunciado, senão FIFO. Ambos apresentam quadros
inteiros sincronizados; FIFO pode acrescentar espera, e Mailbox pode
descartar apresentações intermediárias. O clock emulado permanece igual.

No macOS, C20 consulta a disponibilidade publicada pelo AppKit antes de
adquirir a imagem. Durante transições/oclusão, o trabalho GS é submetido sem
apresentação; retomada e falhas preservam o delegate SDL.
[Mecanismo e limites de concorrência](audio-timing.md#ui-e-consumidor-gs).

## Cobertura das cópias 1:1 no GS

O GS cobre as amostras inteiras entre o início inclusivo e o fim exclusivo
de um sprite. Em Hades, uma tira começa em x=16 e termina em x=31,5.
A próxima começa em x=32. Ampliar essas posições fracionárias direto
deixa colunas descobertas.

O frontend aplica a cobertura nativa a cópias lineares com UV fixo entre
render targets distintos de formato e escala iguais. Com início inteiro
e passo de um texel por pixel nos dois eixos, arredonda a borda final
para cima em coordenadas relativas ao `XYOFFSET` e soma o mesmo delta
em U ou V. Isso conserva a amostragem e as lacunas nativas.

O teste Metal cobre X, Y e uma lacuna nativa em 1×, 2× e 4×. O binário
final preserva imagem e estado do trecho em 1×. As linhas somem no
replay de Hades em 2× e 4×, com ciclos e PCM iguais dentro de cada par.
O teste de janela, áudio físico e cadência permanece aberto.
[Evidência](evidence/gs-sprite-copy-coverage.json).

## Resolução e limites

A escala interna multiplica a grade do GS; tamanho de janela/HiDPI controla
a apresentação. Ampliar a janela não cria detalhe na textura original.
O padrão é 1×. `run <jogo> --scale N` seleciona 1–8× e sobrepõe o manifest,
sem modificar assets, lógica ou clocks. A alteração é feita na constante de
escala do renderer existente; C34 distingue a grade nativa da grade das
fontes renderizadas ao selecionar a amostragem bilinear.
Não há filtro suave adicional de apresentação ativo.

C26 limita a escolha pelos tetos de buffer, storage binding e textura do
adapter. O cálculo cobre os buffers fixos de cache/decode (16 MiB) e o scratch
escalado (8 MiB × N², mais 8 MiB de proveniência quando N > 1); não
representa orçamento total ou buffers dinâmicos
de uma cena. A configuração solicita também o limite de textura anunciado.

C165 conta referências em 64 bits antes de percorrer os bins. A validação
confere o limite dos índices do shader e inclui os dados já enfileirados,
registros de primitivas e configurações, tabela de bins, sentinela e índices
empacotados. Lotes acima do limite são recusados antes do empacotamento.
A recusa conserva os limites dos lotes que governam a visibilidade do
feedback de textura. A fila de paletas e uploads reserva todos os seus
registros na arena antes de emitir comandos. Uploads que colidem com desenhos
pendentes só copiam os bytes após resolver a dependência. `g_data` cresce até
o menor limite entre buffer e storage binding, com troca transacional da alocação.
[Evidência](evidence/gs-bin-capacity.json).

C166 encerra a sessão do Web Recomp quando o renderer recusa um lote.
O consumidor registra a primeira falha e retira os pacotes restantes em
ordem. Isso libera quem espera apresentação, leitura FIFO, estado ou
estatísticas. Uma leitura síncrona cancelada preserva o buffer de destino.
Uma falha na serialização do GS preserva o snapshot anterior. A thread de
emulação observa a falha, finaliza áudio e cartão e retorna código de erro.
A barreira final também cobre erros que chegam depois do limite de quadros.
[Evidência](evidence/gs-capacity-stop.json).

A confirmação requested/effective só aparece após inicialização completa;
mirror apresenta CPU em 1×. O launcher recusa certificar uma execução
ampliada com fallback, erro GPU ou escala efetiva diferente da pedida.

Um cache anterior precisa de `refresh-runtime` antes de pedir escala >1×;
essa recusa ocorre antes de abrir o jogo. Mudar apenas N num runner atualizado
não recompila EE/VU. [Escopo medido e pixels efetivos](performance.md#resolução).
Escalas acima de 1× são experimentais. C34 corrige a fase de cópias
bilineares de fontes renderizadas elegíveis, incluindo triângulos. Na
amostragem pontual de triângulos acima de 1×, C164 calcula as derivadas
UV/STQ por divisão direta pela área e avalia o plano na grade inteira de
subpixels. S, T e Q mantêm a mesma escala até a divisão. No Apple M4,
identidade e perspectiva coincidem com o oráculo em 2–8×, com e sem AA1.
Em 1×, o PCSX2 em software escolhe o texel anterior em X na fronteira
exata do controle de 41×32. O controle original de 32×32 e a perspectiva
também passam em 1× no PS2 Web Recomp.
[Evidência](evidence/gs-point-triangle.json).

Mipmaps, alpha de feedback, entrelaçamento/timing completos, cobertura de
cenas e desempenho sustentado continuam em validação.

## Coerência do decode

C30 trata a marcação em páginas físicas de 8 KiB. Bases GS usam unidades
de 256 bytes; uma página lógica pode atravessar duas páginas físicas.
Marcação e consulta incluem ambas, com wrap nos 4 MiB de VRAM. Uploads só
liberam o decode nativo quando substituem todos os bytes e bits de uma
página física; intervalos contíguos de páginas lógicas são unidos antes
dessa decisão. Formatos com escrita parcial de bits continuam conservadores.
O wrap de coordenadas em 2048 é decomposto em cada eixo antes de calcular
as páginas atingidas por uploads e cópias locais.

Isso impede que o cache de uma única fase descarte subpixels de um target
após upload/cópia não alinhados. O mapa continua sendo um controle
conservador de elegibilidade do decode. A escolha do filtro em C34 usa
máscaras próprias, descritas a seguir.
[Regressões e limites](evidence/gpu-decode-pages.json).

## Origem dos pixels e filtro ampliado

C34 mantém dois mapas de 32 bits por palavra física de VRAM: `R` registra
bits desenhados em alguma fase; `U` registra origem desconhecida. `U`
domina a seleção, inclusive quando o mesmo bit aparece em ambos. Valores
iguais entre fases não provam uma origem nativa ou ampliada.

Desenhos marcam somente bits efetivamente escritos após testes e máscaras.
Uploads nativos limpam apenas os campos substituídos. Cópias transportam os
mapas com os campos normalizados da origem congelada; snapshots congelam
dados e classificação juntos. A CLUT mantém a paleta nativa capturada.

Para fontes disjuntas das escritas do lote, o bilinear consulta a grade
física da origem: `p = (u − 0,5) × N`. Cada tap escolhe sua coordenada e
fase, independentemente da fase do destino. O contrato de ampliação
quantiza a coordenada ao múltiplo de 1/16 de texel físico mais próximo,
com erro máximo de 1/32; isso não é uma afirmação sobre precisão do PS2.
Clamp atua nessa grade antes da separação entre texel nativo e fase.

A elegibilidade é por canal e pelos bits de origem de todos os taps com
peso não nulo, incluindo as dependências de AEM e índices de paleta.
Canais nativos, mistos ou desconhecidos conservam o filtro anterior.
O hint C30 permite pular essa consulta quando toda a fonte é nativa.
Feedback conserva limites de lote, `TEXFLUSH`, leitura da própria palavra
e visibilidade dos snapshots. POINT, decode e 1× mantêm seus caminhos.

Acima de 1×, VRAM e scratch recebem 8 MiB adicionais cada; offsets do
histórico de display permanecem iguais. Estados v7 persistem os mapas.
Estados v6 ampliados na mesma escala entram como desconhecidos; conversões de escala
mantêm o colapso/replicação da fase zero. Contagens são verificadas antes
de alocar vetores ou restaurar a GPU. Isso não torna o load da máquina
inteira atômico: a recusa de um estado malformado conserva a parada segura
do runtime. [Evidência e limites](evidence/gpu-source-provenance.json).

## Cópias locais e capacidade

C31 limita o snapshot de origem à área de cópia do scratch, separada do
histórico de display. Retângulos de até 1.048.576 pixels nativos conservam
o snapshot compacto; acima disso, a cópia congela os 4 MiB físicos da VRAM
em todas as fases da escala e extrai os campos do formato durante a escrita.
Isso evita expandir pixels compactados além da capacidade reservada,
sem aumentar a alocação ou alterar a normalização dos formatos.

A regressão confere a VRAM inteira e uma sentinela do histórico em 1–8×, incluindo o
retângulo máximo de 4095×4095, 13 formatos de origem, direções e wrap.
A fixture C31 usa valores iguais nos destinos que colidem. A ordem entre
escritas diferentes é tratada por C32.
[Método e limites](evidence/gpu-local-copy.json).

## Ordem das cópias locais

C32 conserva o caminho direto quando prova que os campos de destino são
distintos. A prova exige coordenadas sem wrap, largura em páginas compatível
com o pitch e alcance inferior ao período físico de 512 páginas. Nos demais
casos, uma passagem elege o maior índice de destino `y*w+x+1` por campo;
apenas esse pixel escreve, em todas as fases. DIR continua selecionando a
origem congelada. Isso reproduz o contrato do runtime CPU existente.

O buffer transitório cresce sob demanda de 4 a 32 MiB, sem multiplicação
pela escala. Cada cópia limpa seu domínio antes da eleição. Limites do
adapter e falhas de criação são verificados; grupos antigos só são
substituídos após criar os novos, e grupos pendentes não podem executar.
Raster/decode e cópia usam grupos distintos com o mesmo slot 7, em
[interfaces estáticas de entry points diferentes](https://www.w3.org/TR/WGSL/#resource-interface).
O buffer de eleição não integra snapshots; seus valores nunca são reutilizados
como estado entre cópias.

Regressões conferem campos de 4/8/16/24/32 bits, índices vencedores mesmo com
dados iguais, filas, crescimento de buffers e retorno ao decode/raster.
Isso não define a proveniência necessária ao filtro de targets ampliados.
[Contrato, controles e limites](evidence/gpu-copy-order.json).

## Uploads e ordem física

C33 aplica a ordem do stream aos uploads host → VRAM. Operações sem prova
de destinos distintos executam isoladas: a eleição por campo escolhe o
último pixel, que escreve todas as fases. Chunks da mesma imagem só podem
compartilhar um dispatch quando seus intervalos de stream são disjuntos e
a união de seus retângulos tem uma prova de injetividade.

Conflitos com framebuffer, profundidade e texturas de desenhos pendentes
usam interseção circular dos endereços físicos de 4 MiB. Isso impede mover
um upload para antes de um desenho quando a sobreposição atravessa o fim
da VRAM. As interseções de snapshots conservam seu contrato anterior.

A eleição reutiliza o buffer limitado de C32. Limpar 4–32 MiB por chunk
não injetivo tem custo; destinos provados distintos mantêm o caminho
direto. Essa correção não implementa a proveniência ou o novo filtro de
targets ampliados. [Controles e limites](evidence/gpu-upload-order.json).

O supervisor GS encerra seu grupo de teste em `finally`, inclusive no
cancelamento. O teste nativo usa o mesmo supervisor com prazo global
para a matriz ampliada e tempo de drenagem maior que o do filho.

## Agendamento do raster

C28 conserva os bins de primitivas de 16×16 e distribui cada bin entre quatro
grupos de 8×8. O comando C++ e os shaders comum/AA1 compartilham o mapeamento:
o índice linear dividido por quatro escolhe o bin; os dois bits inferiores
escolhem seu quadrante. Posição, fase de subpixel e ordem das primitivas por
pixel permanecem iguais. As tabelas e listas de bins na CPU mantêm seu tamanho.

A fixture de raster compara a VRAM inteira após 13 retângulos em todas as
fases de 1–8×, incluindo formatos compactados, máscaras e cor/Z. Uma região
interior de um gradiente Gouraud verifica analiticamente a posição em cada
fase. Replays de GoW I/II preservam capturas e estado serializado no
trecho conferido. O custo GPU medido e seus limites ficam em
[desempenho](performance.md#raster-gpu); a fidelidade ampliada e o sampler de
targets continuam com os critérios anteriores.

## Descritores de formato

C29 calcula na CPU os descritores de endereçamento da textura, framebuffer
e profundidade ao preparar o estado. Os shaders comum/AA1 e o decode carregam
os mesmos cinco campos por descritor: base, páginas por linha, tabela,
bits de layout e máscara. Isso evita repetir os switches de formato por pixel.
O registro passa de 25 para 40 palavras; aumenta o tráfego de setups, sem
alterar os buffers por pixel. As chaves de cache mantêm os campos originais.

A regressão compara a VRAM inteira com draws CPU em 13 formatos, com CLUT,
UV/STQ, bases próximas ao wrap e decode ligado/desligado. Regiões físicas
separadas preservam todas as observações de cor/Z em cada fase de 1–8×.
[Método, custo e limites](evidence/gpu-format-descriptors.json).

Implementação: `patches/ps2-web-recomp-aa1.toml`, `ps2-web-recomp-display.toml`
e `ps2-web-recomp-presentation.toml`. [Mapa de adaptações](CONTRIBUTIONS.md).
Evidências: [AA1](evidence/aa1-audio-validation.json),
[PCRTC](evidence/gs-pcrtc.json), [sampler](evidence/gs-texture-filter.json),
[VSync](evidence/gs-vsync.json).
[Validação diferencial](differential-testing.md) · [Áudio/cadência](audio-timing.md).

## Feedback do destino no Vulkan

O frontend dispensa barreiras explícitas quando framebuffer fetch garante
ordenação por pixel. Isso não dispensa o device de configurar o render target
como entrada: os flags de feedback ainda selecionam descritores, layout,
subpass e rasterization order. O seletor Vulkan considera a capacidade de
fetch junto aos pedidos de barreira, preservando os predicados originais de
leitura de cor/profundidade. O caminho sem fetch conserva a condição anterior.

A [receita C83](../patches/pcsx2-gs-vulkan-feedback.toml) verifica fonte de
entrada/saída e integra a identidade da árvore ativa. Não modifica shaders,
registradores, geometria, clocks, formatos de estado ou configurações por jogo.
A regressão usa os mesmos 24 casos próprios no Metal e em cada política Vulkan:
cores literais, transparência, textura DECAL/MODULATE e DATE com os dois DATM.
Confere todos os 4.096 pixels por caso; dois desenhos sucessivos são distintos
do `alpha_second_pass` interno. FBMASK e feedback de profundidade seguem com
critérios próprios. O controle de menu cobre o cenário registrado.
[Escopo](evidence/gs-vulkan-feedback.json).

## Profundidade nos passes do teste de alfa no Metal

Nos dispositivos com `broken_shader_depth`, o shader de vértice acrescenta
uma unidade a Z. O shader de fragmento desfaz o deslocamento antes de gravar
a profundidade. Modos como `FB_ONLY` e `RGB_ONLY` podem escrever cor e Z em
passes separados. O device ativa `zfloor` em cada passe de acordo com seu
teste ou escrita de profundidade. A adaptação integra a identidade do cache
de fonte no macOS.

Um sprite próprio cruza o limiar de alfa e confere a cor CT32 e a profundidade
Z32 em toda a região de 64×64, em 1×, 2× e 4×. A fixture cobre os testes de Z
`ALWAYS` e `GREATER`. Reverter a adaptação reproduz o desvio de uma unidade
em `FB_ONLY` e `RGB_ONLY` no mesmo componente.
[Adaptação](../patches/pcsx2-metal-alpha-depth.toml) ·
[Evidência](evidence/metal-alpha-test-depth-c1146.json).

## Estado do componente Vulkan

`NativeDevice` seleciona operações de host do device original; o frontend
GS e as decisões de desenho permanecem compartilhados. Metal conserva seu
envelope e suas bibliotecas GPU. Vulkan usa magic própria e GS5, com
os mesmos targets, épocas, dirty records, GIF, primitivas pendentes e
histórico de frames ociosos. O leitor GS4 permanece disponível com seu limite
de histórico anterior.

O GS pode escolher D32 sem stencil quando usa framebuffer fetch. O envelope
Vulkan registra essa capacidade. O codec conserva os bits f32 e, quando
existe, o plano S8; slots de stencil ausente são zero explícito. Dados não
zero nesses slots e capacidades diferentes são recusados antes de Defrost.
As cópias respeitam layouts/barreiras e coerência VMA; o staging só é consumido
após conferir a fence da fila original. Não há espera nova por frame.

O teto nativo de 576 MiB é compartilhado entre save, load e a seção da ponte;
GS/wgpu conserva 18 MiB. O tamanho codificado inclui targets comprimidos,
portanto pixels brutos maiores que 18 MiB não bastam para testar o limite.
O programa próprio usa uploads GPU pouco compressíveis em 1×/4×, altera e
restaura os targets e exige resave byte a byte igual. Uma segunda execução
carrega o arquivo e produz continuação integralmente igual. Recusas de
formato/checksum/layout/escala conservam os dados vivos; três cabeçalhos
inválidos exercitam a ponte antes de alocar o payload. Não é um teste de
576 MiB ou de retomada grande da máquina inteira.
[Capacidade e limites](evidence/native-state-capacity.json).

Esse contrato pertence ao componente. As famílias de snapshots do runner
C68 e a homologação dos jogos Linux não são ampliadas por ele.
[Build e limites](development.md#componente-gsvulkan-em-linux).
