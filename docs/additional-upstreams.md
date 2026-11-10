# Fontes suplementares

**Português (Brasil)** · [English](en/additional-upstreams.md)

A auditoria inicial abaixo corresponde a 4/11/2026; a revisão complementar
de 9/11 está registrada ao final.

Os seis links enviados durante o teste foram consultados por revisão fixa,
fontes, configuração de build, licenças e amostras de atividade. Inventário
reproduzível: `evidence/additional-upstreams.json`, gerado com
`python3 scripts/audit_upstreams.py --additional`. Nenhum executável desses
projetos foi instalado ou executado. Não importamos seus números de FPS
como resultados desta máquina.

| Projeto e revisão | Evidência consultada | Decisão |
|---|---|---|
| [Tobiichi-Port](https://github.com/YYOzcan/Tobiichi-Port/tree/471c83180a8df575cff4abd3fae6c043b5096925) | GPL-3.0; CMake do runtime, gerador VU, dispositivo de áudio e estado por subsistema. Inclui uma árvore PS2Recomp e material de KIexster/Waffle. | REFERENCE para investigação; em 10/11 o usuário escolheu a base comum PS2 Web para GoW I, sem importar este ABI/renderer. Windows/Linux declarados; macOS não foi compilado aqui. |
| [CodeAbhi826/God-Of-War-Recomp](https://github.com/CodeAbhi826/God-Of-War-Recomp/tree/ea5f61bf61f3faf972a816cf9ba2309b0f9876ef) | Fork de Waffle, branch `android`, GPL-3.0. CMake tem rotas Android/Vulkan e desktop/OpenGL; VU usa o modelo PS2Recomp. | REFERENCE para ARM64 e GoW I. Android ARM64 não comprova backend Apple/Metal. Não usar APK ou código derivado de jogo distribuído por terceiros. |
| [Waffle565/God-Of-War-Native-Port](https://github.com/Waffle565/God-Of-War-Native-Port/tree/514f89186f1926edaf4807696a59557679c7d517) | Já auditado; revisão atual conferida. Gerador VU, latência de flags entre blocos, áudio e estado de áreas. A documentação registra também divergências da tradução VU frente à referência. | REFERENCE/ADAPT posterior, via base licenciada do adaptador GoW I. Não há licença raiz detectada nesta revisão; o inventário não trata isso como licença permissiva. Não presumir equivalência por uma imagem correta. |
| [Jakeschincariol/console-skill](https://github.com/Jakeschincariol/console-skill/tree/a508929f1e8f5dd6f54afe489fd74340df3b6f74) | MIT; SKILLs de reverse/sound/tester/anywhere e fontes `run.py`/`abdiff.py`. O runner julga logs além do exit code, isola processos e limita duração; o comparador aceita registradores e memória. | REFERENCE para protocolo de regressão e comparação futura com PCSX2. Não é runtime nem correção de FPS. Sem instalação global ou adoção das receitas de reconstrução de física/mods. O pedido de preservar gameplay prevalece. |
| [Vnnc1/gow-native-pc](https://github.com/Vnnc1/gow-native-pc/tree/d28a63d3fd0f2a412ff9018b52d2a9a3cbdb18fd) | GPL-3.0; pilha numerada de patches. Fontes de multiplicação larga no mixer, métricas de espera, replay VU e codegen VU; `games/gow2/README.md` marca GoW II como planejado. | REFERENCE, sem plano de integrar PS2Recomp ao produto. Útil para distinguir overflow de áudio, starvation e gargalos de VU. JIT x64 não serve diretamente ao M4; patches não correspondem aos arquivos/ABI de PS2 Web Recomp. Não habilitar o modo VU aproximado que admite divergências. |
| [cxldsakeb/GoW2-nativo-PS2](https://github.com/cxldsakeb/GoW2-nativo-PS2/tree/5145dad446d2deb9276238e8d646c915bce988fb) | GPL-3.0; `.gitmodules`, `.recomp.json`, overrides reais, profiler do host, CMake do launcher e `docs/NOTES.md`. Fixa `DaniSBR1/PS2Recomp`, branch `godofwar2`, submodule `55cadbf`; alvo Windows, SCUS-97481 v1.01. | REFERENCE forte para GoW II; o produto mantém a base PS2 Web comum aos dois jogos. Notas distinguem FPS interno, VBlank, VU nativa, IOP e FINISH; relatam correções de DMA/áudio/GS. Não trocar o backend já funcional antes de medir nossa cobertura AOT. Overrides de endereços exigem identificar a revisão exata. |

## Aplicação ao problema observado

Os projetos reforçam a importância de compilar a VU e medir esperas. Isso
coincide com o perfil local: a primeira arena usava 424 programas ausentes
do scan inicial, e o worker VU estava no interpretador. O PS2 Web Recomp já
possui captura, compilador estático e `PS2_VU_CHECK`; reutilizamos esses
recursos pelo novo comando `compile-vu`. Nenhum código do runtime GPL foi
copiado para o adaptador MIT ou para o runtime PS2 Web Recomp.

A correção de multiplicação larga do mixer Vnnc1 resolve overflow naquele
runtime; não demonstra a causa do som picotado no nosso. A hipótese local
de falta de amostras por baixa velocidade precisa ser confrontada com a
nova execução e com o código SDL/SPU2 antes de qualquer patch de áudio.

O segundo caminho continua separado: KIexster e seu PS2Recomp fixado são a
base inicial de GoW I. Os novos forks fornecem referências para revisar essa
integração, sem importar presets, cheats ou alterações de gameplay.

## Referência complementar — 9/11/2026

[exoteric33/ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp/tree/830c7c33f8fc82d23825c019716563602fe5afd9),
revisão `830c7c33f8fc82d23825c019716563602fe5afd9`, MIT, mesma família do
runtime GoW II. Licença/README e trechos selecionados de FPU, SIO2 e SPU2
foram lidos; outros arquivos baixados foram apenas inventariados. Não é
auditoria integral. O README atribui a petarsti uma campanha de GoW II do
início ao fim; esse relato não foi reproduzido localmente.

Decisão **REFERENCE**, sem alterar pins, instalar binários, executar scripts
remotos ou importar código. As pistas são semântica COP1, recuperação de card
e roteamento/reverb SPU2. O runtime fixado deixa o reverb sem implementação.
Um probe privado extraiu a função `mul15` exata da referência e usou somas
sintéticas próprias: o controle de 16.384 passou; 786.408 com coeficiente
32.767 provocou overflow assinado detectado por UBSan. Isso testa um caminho
aritmético, não prova que essa condição ocorre na campanha nem valida o DSP.
Não adotar o caminho sem corrigir/validar aritmética, roteamento e estado.

Revisão, hashes, URLs por arquivo, escopo e resultados:
[native-recomp-reference.json](evidence/native-recomp-reference.json).
