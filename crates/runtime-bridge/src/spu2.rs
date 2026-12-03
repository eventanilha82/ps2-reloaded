//! Explicit experimental SPU2 selection; unsupported combinations never fall back.
use crate::gs_backend::Backend as Graphics;
use anyhow::{Result, bail};
use serde::{Deserialize, Serialize};

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, Deserialize, Serialize)]
#[serde(rename_all = "kebab-case")]
pub enum Backend {
    #[default]
    WebRecomp,
    Pcsx2,
}
impl Backend {
    pub fn parse(name: &str) -> Result<Self> {
        match name {
            "web-recomp" => Ok(Self::WebRecomp),
            "pcsx2" => Ok(Self::Pcsx2),
            _ => bail!("Unknown SPU2 backend {name}"),
        }
    }
    pub fn name(self) -> &'static str {
        match self {
            Self::WebRecomp => "web-recomp",
            Self::Pcsx2 => "pcsx2",
        }
    }
    pub fn snapshot_format(self, graphics: Graphics) -> Result<u32> {
        Ok(self.snapshot_formats(graphics)?.0)
    }
    // Old origins stay verifiable; their binaries keep their original readers.
    pub fn supports_snapshot_format(self, graphics: Graphics, format: u32) -> Result<bool> {
        let (current, previous) = self.snapshot_formats(graphics)?;
        Ok(format == current || previous.contains(&format))
    }
    fn snapshot_formats(self, graphics: Graphics) -> Result<(u32, &'static [u32])> {
        self.formats_for_arch(graphics, std::env::consts::ARCH)
    }
    fn formats_for_arch(self, graphics: Graphics, arch: &str) -> Result<(u32, &'static [u32])> {
        match (graphics, self) {
            (Graphics::Metal, Self::WebRecomp) => Ok((46, &[12, 16, 26, 36])),
            (Graphics::Metal, Self::Pcsx2) => Ok((47, &[13, 17, 27, 37])),
            (Graphics::Wgpu, Self::WebRecomp) => Ok((45, &[10, 11, 15, 25, 35])),
            (Graphics::Vulkan, audio) => {
                let base = match arch {
                    "x86_64" => 18,
                    "aarch64" => 20,
                    _ => bail!("Unsupported Vulkan snapshot ABI {arch}"),
                };
                let old = base + u32::from(audio == Self::Pcsx2);
                let previous: &'static [u32] = match old {
                    18 => &[18, 28, 38],
                    19 => &[19, 29, 39],
                    20 => &[20, 30, 40],
                    21 => &[21, 31, 41],
                    _ => unreachable!(),
                };
                Ok((old + 30, previous))
            }
            (Graphics::Direct3d12, audio) if arch == "x86_64" => Ok(match audio {
                Self::WebRecomp => (52, &[22, 32, 42][..]),
                Self::Pcsx2 => (53, &[23, 33, 43][..]),
            }),
            _ => bail!(
                "SPU2/{} is not qualified with GS/{}; no fallback selected",
                self.name(),
                graphics.name()
            ),
        }
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn selection_has_distinct_state_contracts_and_no_fallback() -> Result<()> {
        assert_eq!(Backend::default(), Backend::WebRecomp);
        for audio in [Backend::WebRecomp, Backend::Pcsx2] {
            assert_eq!(Backend::parse(audio.name())?, audio);
            let json = serde_json::to_string(&audio)?;
            assert_eq!(serde_json::from_str::<Backend>(&json)?, audio);
            assert_eq!(
                audio.formats_for_arch(Graphics::Direct3d12, "x86_64")?.0,
                52 + u32::from(audio == Backend::Pcsx2)
            );
            assert!(
                audio
                    .formats_for_arch(Graphics::Direct3d12, "aarch64")
                    .is_err()
            );
        }
        for (graphics, audio, current, readable) in [
            (
                Graphics::Metal,
                Backend::WebRecomp,
                46,
                vec![12, 16, 26, 36, 46],
            ),
            (
                Graphics::Metal,
                Backend::Pcsx2,
                47,
                vec![13, 17, 27, 37, 47],
            ),
            (
                Graphics::Wgpu,
                Backend::WebRecomp,
                45,
                vec![10, 11, 15, 25, 35, 45],
            ),
        ] {
            assert_eq!(audio.snapshot_format(graphics)?, current);
            for format in 0..=53 {
                assert_eq!(
                    audio.supports_snapshot_format(graphics, format)?,
                    readable.contains(&format)
                );
            }
        }
        assert!(Backend::Pcsx2.snapshot_format(Graphics::Wgpu).is_err());
        for (arch, base) in [("x86_64", 18), ("aarch64", 20)] {
            for (audio, offset) in [(Backend::WebRecomp, 0), (Backend::Pcsx2, 1)] {
                assert_eq!(
                    audio.formats_for_arch(Graphics::Vulkan, arch)?,
                    (
                        base + offset + 30,
                        &[base + offset, base + offset + 10, base + offset + 20][..]
                    )
                );
            }
        }
        assert!(
            Backend::WebRecomp
                .formats_for_arch(Graphics::Vulkan, "riscv64")
                .is_err()
        );
        assert!(Backend::parse("automatic").is_err());
        assert!(serde_json::from_value::<Backend>(serde_json::json!("unknown")).is_err());
        Ok(())
    }
}
