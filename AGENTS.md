# PS2 Reloaded

Leia `docs/research.md`, `docs/progress.md` e `docs/compatibility.md` antes de
alterar a integração. O pedido original prioriza GoW II e macOS ARM64.

- Preserve a lógica original. Reutilize o SDK e os runtimes; não crie outro
  emulador, compilador MIPS ou renderer.
- O SDK é fixado em Cargo.toml. Leia suas instruções em
  `third_party/rea-launcher-sdk/AGENTS.md` e
  `third_party/rea-launcher-sdk/docs/STANDARDS.md`. Este projeto
  está na fase CLI nativa; receitas Win32/Wine, GUI e release do template não
  constituem validação desta plataforma. Não adicione waivers por conta própria.
- Use `scripts/cargo.sh` para manter o cache Cargo no workspace.
- `scripts/check.sh` é o check normal; `--native` acrescenta o teste integrado.
- Inputs comerciais são somente leitura. Nunca versionar ISO/BIOS/ELF/IRX,
  assets, dumps de memória ou código gerado a partir de jogos. Fixtures são
  próprias e sintéticas. Dados extraídos ficam em `.work/`, ignorados.
- Saves são persistentes. Rebuilds não removem ou reescrevem memory cards.
- Dependências ficam fixadas em `third_party/pins.toml` e Cargo.lock. Não
  executar scripts remotos sem revisão. Não alterar checkouts para esconder
  um patch: adaptações são reproduzidas na área privada pelo runtime-bridge.
- Registre paradas reais, patches, testes e revisões; mantenha
  `docs/progress.md` atualizado. Build, boot, menu, gameplay e campanha são
  estados diferentes. O hash/serial de um arquivo não prova compatibilidade.
- Não inferir sucesso pelo exit code do runner: conferir o motivo de parada.
- Não instalar ferramentas globais, publicar, enviar mensagens externas ou
  modificar arquivos fora do workspace sem autorização específica.
- GoW I e GoW II usam PS2 Web Recomp → wgpu → Metal, por decisão explícita
  do usuário em 10/11/2026. Em 15/11/2026, o usuário priorizou a prova do
  GS/Metal reutilizado do PCSX2, preservando a execução AOT. Em 17/11/2026,
  o usuário aprovou priorizar a estabilização do GS/Metal no macOS.
  Rust orquestra o build gráfico pelo alvo: Metal no macOS, Vulkan no Linux
  e Direct3D 12 no Windows; seleção não comprova execução nessas plataformas.
  GS/wgpu fica experimental, com retirada após validação do substituto.
  Reutilize o host de janela/áudio e os backends do GS. O componente experimental
  fica em `native/gs_wgpu`, com licença GPL própria. Preserve o caminho
  vigente até o aceite; não reimplemente o frontend GS. macOS/Windows/Linux
  permanecem como alvos. Aceite exige fidelidade, desempenho,
  transições de janela e build/execução próprios em cada plataforma.
  Valide cada jogo com código gerado e saves próprios.
  PS2Recomp/KIexster são referências históricas; não importar seu ABI ou renderer.
- Mantenha o projeto enxuto: registre componentes substituídos e a condição
  de retirada na arquitetura; remova após validar o substituto. Não mantenha
  implementações concorrentes sem finalidade. Preserve saves e evidências.
- Git: commits focados no formato Conventional Commits; branches `codex/...`
  e pull requests para `main`. Não reescrever histórico publicado. Atualize
  as páginas PT/EN relacionadas e execute `scripts/check.sh` antes de enviar.
  O repositório remoto deve permanecer privado até autorização explícita.

