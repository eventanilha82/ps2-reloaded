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
e `.tools/` permanecem no mesmo local. Isso descreve o procedimento manual
sobre payload íntegro; a qualificação de atualização permanece separada.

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

O candidato da revisão C48 parte de uma `main` limpa. A extração em pasta
com apóstrofo e caracteres não ASCII conserva inventário, permissões e
assinatura ad hoc. O bootstrap real e o teste GPU sintético passam com rede
bloqueada, fontes/artefatos abertos em cache e as mesmas ferramentas instaladas.
Shims de Rust/Cargo recusam execução; a CLI empacotada conserva seu hash.
Isso qualifica o consumo local com dependências preparadas, sem comprovar uma
instalação por download em máquina limpa ou adoção do GS/Metal experimental.
[Artefato, hashes e limites](evidence/macos-package.json).

O candidato GS/Metal da revisão `ef706ca` também parte de `main` limpa e
inclui as fontes/shaders fixados. Uma extração fora do projeto executa o
bootstrap e compila AOT/GS com rede e leitura do checkout original bloqueadas,
sem Rust/Cargo e preservando os arquivos do pacote. O componente GPU passa
8.490 casos próprios; a CLI executa loops próprios de quatro frames em
1×/2×/4× com Homebrew/cache GS bloqueados. Esses loops não desenham primitivas;
o gate de pixels do componente é separado. Headers/bibliotecas de build
continuam sendo os instalados no mesmo host. Não qualifica download em máquina
limpa, atualização, jogos ou FPS/áudio.
[Artefato, controles e limites](evidence/macos-native-gs-package.json).

O ZIP de referência `5e03740` também compila os dois GoWs das ISOs com
SPU2 original, sem importar AOT de desenvolvimento. Em 2×, vinte capturas
e os WAVs completos coincidem com o runner de controle. O teste detectou
que o registro mudava o nome de boot para BOOT.ELF; C55 corrige os novos
artefatos. O ZIP contendo essa correção ainda precisa ser gerado e
qualificado. Escuta, estado completo e desempenho mantêm seus próprios gates.
[Identidade de boot e limites](evidence/native-gs-boot-identity.json).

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

O ZIP qualificado em C48 cobre o runtime padrão anterior. A opção de
entradas GS/Metal tem qualificação local com dependências preparadas; adoção
do backend, instalação/atualização e critérios de entrega permanecem abertos.

## Critérios de entrega

O candidato ad hoc permite teste local; não tem Developer ID nem notarização.
A distribuição macOS exige identidade de assinatura configurada, assinatura
de distribuição, submissão efetiva à Apple e validação do artefato obtido.
Não há certificado Developer ID disponível no host de desenvolvimento atual.
Build/execução Linux x86_64 e Windows x86_64 têm critérios próprios; o sucesso
da CLI na CI Linux não demonstra runtime gráfico nem compatibilidade de jogos.

[Evidência do pacote](evidence/macos-package.json) ·
[Plataformas e jogos](compatibility.md) · [Plano M0–M7](master-plan.md).
