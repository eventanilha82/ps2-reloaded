use std::process::Command;

#[test]
fn cli_contract() {
    let cases: &[(&str, &[&str])] = &[
        ("help.txt", &["--help"]),
        ("inspect.txt", &["inspect", "--help"]),
        ("build.txt", &["build", "--help"]),
        ("run.txt", &["run", "--help"]),
        ("verify.txt", &["verify", "--help"]),
        ("compile-vu.txt", &["compile-vu", "--help"]),
        ("refresh-runtime.txt", &["refresh-runtime", "--help"]),
        ("doctor.txt", &["doctor", "--help"]),
        ("probe-runtime.txt", &["probe-runtime", "--help"]),
        ("version.txt", &["--version"]),
    ];
    for (name, args) in cases {
        let output = Command::new(env!("CARGO_BIN_EXE_ps2-reloaded"))
            .args(*args)
            .env_remove("PS2RECOMP_PROJECT")
            .env("NO_COLOR", "1")
            .env("COLUMNS", "100")
            .output()
            .expect("Run the real CLI for the snapshot");
        assert!(output.status.success(), "CLI contract failed: {name}");
        rea_launcher::snapshot!(name, String::from_utf8(output.stdout).unwrap());
    }
}
