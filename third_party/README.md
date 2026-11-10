# Dependências / Dependencies

PS2 Reloaded usa o código de recompilação e runtime do **PS2 Web Recomp**,
de **Samir Nuri**, com o núcleo Rust do **REA Launcher SDK**, de AkitaOnRails
e contribuidores. SDL2 fornece janela/input/áudio e wgpu-native fornece a API
gráfica. As tabelas IPU herdadas preservam o crédito e notice BSD de Play!.

Nesta pasta, [pins.toml](pins.toml) fixa revisões e hashes. O bootstrap baixa
os checkouts para diretórios locais ignorados pelo Git; Cargo resolve o SDK
pela revisão fixada. Nossas adaptações ficam em `patches/` e são aplicadas
em staging privado. `[ci.gitleaks]` configura o scanner de desenvolvimento.

[Créditos e responsabilidades](../docs/credits.md) · [Licenças](../THIRD_PARTY.md)

PS2 Reloaded uses **PS2 Web Recomp**'s recompilation/runtime code by **Samir
Nuri**, with the **REA Launcher SDK** Rust core by AkitaOnRails and contributors.
SDL2 supplies window/input/audio; wgpu-native supplies the graphics API.
Inherited IPU tables retain Play!'s BSD attribution/notice.

[pins.toml](pins.toml) fixes revisions/hashes. Bootstrap fetches ignored local
checkouts; Cargo resolves the pinned SDK revision. Our `patches/` adaptations
are applied to private staging. `[ci.gitleaks]` configures development scanning.

[Credits and responsibilities](../docs/en/credits.md) · [Licenses](../THIRD_PARTY.en.md)
