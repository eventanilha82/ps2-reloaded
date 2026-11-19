# Distribuição

**Português (Brasil)** · [English](en/distribution.md)

A M7 prepara um pacote do framework para macOS ARM64. O candidato contém a
CLI release, fontes publicáveis do projeto, manifests e notices das crates
resolvidas para o alvo. Não contém ISOs, BIOS, código gerado dos jogos,
executáveis dos jogos, cards ou caches do desenvolvedor.

## Candidato local macOS

No checkout de desenvolvimento, `python3 scripts/package_macos.py` compila a
CLI, confere ARM64 e dependências de sistema, aplica assinatura ad hoc e
produz um ZIP em `dist/`. O inventário `package.json` registra SHA-256 e
permissões de cada arquivo, revisão de origem, alterações locais e licenças.
A verificação é de integridade em relação ao inventário; a autenticidade
exige obter o SHA do ZIP por um canal confiável.

Depois de extrair em uma pasta gravável:

```sh
python3 scripts/package_macos.py --verify .
bash scripts/bootstrap.sh --dependencies-only
./ps2-reloaded doctor
./ps2-reloaded inspect "/caminho/para/seu-jogo.iso"
./ps2-reloaded build "/caminho/para/seu-jogo.iso"
./ps2-reloaded run gow2
```

O bootstrap obtém somente dependências abertas fixadas e prepara ferramentas
em `.tools/`, `.cache/` e `.work/`. O modo `--dependencies-only` preserva a
CLI pronta e dispensa Rust/Cargo na instalação de consumo. Git, Python 3.11+
e Xcode Command Line Tools devem estar disponíveis no Mac. Builds locais
continuam exigindo espaço, compilador e a cópia do jogo do usuário.

Verifique o inventário antes da preparação: ferramentas, builds e testes
criam arquivos adicionais. Não mova caches/receipts já construídos para outra
pasta; eles registram caminhos absolutos. Cards são persistentes e precisam
ser preservados nas atualizações. [Persistência](memory-cards.md).

## Verificação após o bootstrap

`--verify` exige a extração intacta. Depois do bootstrap, use:

```sh
python3 scripts/package_macos.py --verify-installed .
```

Esse modo confere hashes, permissões e caminhos dos arquivos declarados no
inventário. Recusa links no arquivo ou em seus diretórios e mantém a validação
das fontes/shaders GS. Não percorre builds, caches, configurações adicionais
ou saves. Arquivos extras não são certificados; o inventário continua sem
substituir a autenticação do ZIP pelo canal de distribuição.

Para sobrepor uma versão, extraia-a em uma pasta separada e preserve o caminho
da instalação existente. Com os processos encerrados e os dois caminhos
em `PS2_NEW_PACKAGE` e `PS2_INSTALLED_PACKAGE`, a sequência é:

```sh
python3 "$PS2_NEW_PACKAGE/scripts/package_macos.py" --verify "$PS2_NEW_PACKAGE" &&
python3 "$PS2_NEW_PACKAGE/scripts/package_macos.py" --verify-installed "$PS2_INSTALLED_PACKAGE" &&
ditto "$PS2_NEW_PACKAGE" "$PS2_INSTALLED_PACKAGE" &&
python3 "$PS2_INSTALLED_PACKAGE/scripts/package_macos.py" --verify-installed "$PS2_INSTALLED_PACKAGE"
```

A conferência anterior interrompe a sequência quando o conteúdo gerenciado
foi modificado. A sobreposição usa o `ditto` do macOS; `.work/`, `.cache/`
e `.tools/` permanecem no mesmo local. O procedimento manual
sobre payload íntegro foi qualificado no mesmo caminho; não é um atualizador
automático. [Escopo](evidence/macos-gs4-update.json).

## Entradas GS/Metal no pacote

Para incluir o archive GS fixado e os três shaders Metal da versão instalada:

```sh
python3 scripts/package_macos.py --gs-source-archive "/caminho/pcsx2-original-source.tar.gz"
```

O empacotador confere revisão e SHA-256 antes de compilar a CLI. As fontes
abertas seguem em `share/gs-source/pcsx2-source.tar.gz`; os três `.metallib`,
em `share/gs-metal/v2.8.2`. `package.json.native_gs` vincula os quatro arquivos
às fontes/recursos fixados e à licença GPL do GS. O ZIP conserva as fontes do
adaptador e os avisos; o runner de cada jogo é construído localmente.

Depois de conferir o inventário e executar o bootstrap, o fluxo opt-in usa
as mesmas ações da CLI:

```sh
./ps2-reloaded build "/caminho/para/seu-jogo.iso"
./ps2-reloaded build-gs gow2 share/gs-source/pcsx2-source.tar.gz
./ps2-reloaded verify gow2 --native-gs
./ps2-reloaded run gow2 --native-gs --scale 2
```

O build GS requer `pkg-config` e os headers/bibliotecas nas versões fixadas
em `build_dependency` e `gs_macos_runtime`; eles não são instalados pelo
empacotador. Rust prefere os shaders do pacote e recusa dados alterados,
ausentes ou vinculados, sem recorrer à instalação de desenvolvimento para
ocultar um pacote incompleto. Os artefatos construídos recebem recursos e
fechamento de dylibs próprios. O caminho continua experimental e mantém
aceite de consumo, jogos, janela/áudio e desempenho separado.

## Qualificação atual

O candidato do commit `b4893ec`, de `main` limpa, contém C59 e GS4/C57/C58,
com fontes/shaders fixados, inventário e assinatura ad hoc conferidos fora
do checkout. O consumidor usa ferramentas/dependências já instaladas, sem
executar o compilador Rust nem Cargo ou baixar outra versão de ferramenta.

A atualização C58→C59 conserva cards, configuração adicional, receipts
normais, AOT e artefatos GS anteriores. O preflight recusa tanto o candidato
quanto a instalação adulterados antes da cópia. A nova CLI executa os runners
antigos; `build-gs` adota o runtime novo reutilizando o AOT. Sobrepor o pacote
por si só não recompila os executáveis existentes.

O programa MIPS sintético compara valores publicados de seis casos VIF em
console: oito palavras divergentes no controle C58 e zero no C59. GoW I/II mantêm as vinte capturas,
WAV e ciclos nos replays de 3.001 frames em 2×. Estados brutos entre revisões
permanecem diferentes, sem normalização. No mesmo runner C59, a retomada
conserva as 61 imagens pós-load, estado final inteiro, ciclos e PCM por jogo,
incluindo o primeiro frame. A fronteira PCM é observada; mudar o input altera
imagens, estado e áudio. [Pacote e atualização C59](evidence/macos-c59-update.json).

Builds negam rede/leitura do checkout; runners negam também Homebrew/cache
GS e usam recursos e oito dylibs próprios. O aceite é finito, no mesmo Mac
preparado, sem janela, escuta, AV sync ou FPS. Sobreposição manual concluída
não comprova atomicidade, recuperação de interrupção ou updater automático.

A leitura GS3→GS4 e seus controles gráficos/PCM anteriores mantêm evidência
própria. [GS4](evidence/macos-gs4-package.json) ·
[Migração GS3→GS4](evidence/macos-gs4-update.json).

## Bibliotecas do GS/Metal

`build-gs` prepara cópias das oito dylibs efetivamente ligadas ao GS nativo,
incluindo Brotli e SharpYUV transitivos. Versões instaladas, hashes e avisos
estão fixados em `pins.toml`; nenhuma instalação global é feita. O build
confere o fechamento real, recusa dependência desconhecida/ambígua e conserva
os arquivos de desenvolvimento originais.

As cópias usam `@rpath`/`@loader_path`, recebem assinatura ad hoc e acompanham
o runner em diretório identificado por hash. O recibo verifica todos os
arquivos e avisos antes de executar. A preparação segue as
[orientações Apple para referências relativas](https://developer.apple.com/documentation/xcode/embedding-nonstandard-code-structures-in-a-bundle).

A prova sintética executa em 1×/2×/4× com leitura de Homebrew/cache GS negada.
Uma cópia fora do projeto também executa com origem e rede bloqueadas;
assinaturas e instruções das oito bibliotecas são conferidas. São testes
sem janela, com áudio dummy, que não aceitam fidelidade dos jogos ou FPS.
[Evidência e limites](evidence/macos-gs-libraries.json).

O runtime padrão e a opção GS/Metal conservam contratos separados.
O pacote GS4 tem qualificação local com dependências preparadas; adoção,
instalação limpa e distribuição confiável permanecem abertas.

## Critérios de entrega

O candidato ad hoc permite teste local; não tem Developer ID nem notarização.
A distribuição macOS exige identidade de assinatura configurada, assinatura
de distribuição, submissão efetiva à Apple e validação do artefato obtido.
Não há certificado Developer ID disponível no host de desenvolvimento atual.
Build/execução Linux x86_64 e Windows x86_64 têm critérios próprios; o sucesso
da CLI na CI Linux não demonstra runtime gráfico nem compatibilidade de jogos.

[Evidência do pacote](evidence/macos-package.json) ·
[Plataformas e jogos](compatibility.md) · [Plano M0–M7](master-plan.md).
