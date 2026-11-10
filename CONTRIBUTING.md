# Contribuir / Contributing

[Português](#português) · [English](#english)

## Português

O projeto está na fase CLI nativa, com GoW II/macOS ARM64 como prioridade.
Leia `AGENTS.md`, `docs/research.md`, `docs/progress.md` e
`docs/compatibility.md`. Não reescreva gameplay, compilador ou renderer.

Use branches `codex/<tema>` e pull requests para `main`. Commits devem ser
pequenos e coerentes: `feat:`, `fix:`, `test:`, `docs:`, `ci:` ou `chore:`.
Cada commit precisa explicar o resultado concreto; mantenha correções de
comportamento com sua regressão. Não altere datas para simular histórico.
Não reescreva commits já publicados. Prefira squash no merge de um PR.

Antes de enviar:

```sh
./scripts/check.sh
python3 scripts/repo_check.py
```

Mudanças nativas também exigem `./scripts/check.sh --native` e, para gráficos,
`python3 scripts/native_smoke.py --gpu` numa máquina com Metal real. CI Linux
valida Rust/CLI e organização; não certifica execução de jogos no macOS.
Use `scripts/cargo.sh`; não instale ferramentas globais como parte de um fix.

O SDK fornece os helpers de snapshots. Os contratos da CLI ficam em
`crates/launcher/tests/snapshots/`. Para uma mudança intencional, use
`REA_UPDATE_SNAPSHOTS=1 ./scripts/cargo.sh test -p ps2-reloaded --test snapshots`
e revise o diff completo; não regenere para esconder uma regressão.

Atualize a página PT e sua equivalente em `docs/en/`. Resultados numéricos
ficam em `docs/evidence/`, compartilhados entre idiomas. Use `${PROJECT}` e
`${LOCAL_HOME}` em evidências publicáveis; originais ficam em `.work/`.
O diário cronológico completo permanece em português, com estado atual em inglês.

Nunca adicione ISO/BIOS/ELF/IRX, cards, snapshots, memória, assets ou C++
gerado de jogos. Fixtures são sintéticas próprias. Não force arquivos
ignorados para o índice. Checkouts e ferramentas não são vendorizados.
Preserve saves e fixe dependências; qualquer patch próprio precisa de
preimage exato, teste que falha na base e rascunho em `docs/CONTRIBUTIONS.md`.

Antes de push, execute o scanner do SDK com gitleaks 8.30.1:

```sh
REA_GITLEAKS="$PWD/.tools/gitleaks/8.30.1/gitleaks" \
  third_party/rea-launcher-sdk/scripts/prepush-scan --all .
```

Esse caminho local pode ser substituído por uma instalação já existente.
O scanner não deve imprimir credenciais. A CI usa a versão fixada pelo SDK.
O arquivo Linux de CI também está em `third_party/pins.toml`: download pela
API oficial, SHA-256 e versão conferidos com o SDK antes de executar. A
varredura completa permanece obrigatória; falha de download/checksum não é
convertida em sucesso. Ferramentas globais do host não são alteradas.
O template genérico Win32/GUI/release do SDK não valida esta fase nativa;
não acrescente waivers nem declare conformidade de release por causa da CI.
Nenhum envio a upstream, release ou mudança de visibilidade é automático.

## English

The current phase is a native CLI, prioritizing GoW II/macOS ARM64. Read
`AGENTS.md` and the research, progress and compatibility pages. Reuse the
existing runtime/compiler/renderer and preserve original gameplay.

Use `codex/<topic>` branches and pull requests into `main`. Make focused,
coherent Conventional Commits (`feat`, `fix`, `test`, `docs`, `ci`, `chore`).
Keep behavior fixes with their reproducing regressions. Do not manufacture
historical dates or rewrite published commits. Prefer squash merging a PR.

Run the two normal checks above. Native changes also require `--native`;
graphics changes require `native_smoke.py --gpu` on real Metal. Hosted Linux
checks do not validate macOS game execution. Use the workspace Cargo wrapper.

CLI snapshots use the pinned SDK helper. Update them only for intentional
contract changes using the command above, then review the diff. Maintain
Portuguese/English pages together; numerical evidence is shared. Public logs
use path placeholders and raw originals stay ignored.

Never commit commercial inputs, BIOS, generated game code, game assets,
memory, snapshots or saves. Keep synthetic fixtures, pinned dependencies,
exact patch preimages, old-code failure evidence and local upstream drafts.
Run the SDK pre-push scanner with pinned gitleaks; do not print credentials.
The CI Linux archive is also pinned in `third_party/pins.toml`, fetched through
the official API and checked against the SDK's version/SHA-256 before running.
The full scan remains mandatory; download/checksum failure is not success.
No host-global tools are changed.

The generic Win32/GUI/release template is not validation for this native CLI
phase. Do not add waivers or claim release conformance. Upstream messages,
game releases and visibility changes require their own owner authorization.

## Organização / Organization

O [guia de desenvolvimento](docs/development.md) descreve responsabilidades,
caches privados, revisão e limpeza recuperável. O bundle das branches
retiradas fica privado, fora do Git publicável.

The [development guide](docs/en/development.md) documents responsibilities,
private caches, review and recoverable cleanup. Retired-branch bundles stay
private, outside publication candidates.
