//! GPU build policy. Selection does not certify a platform's execution.
use anyhow::{Result, bail, ensure};
use serde::{Deserialize, Serialize};

#[derive(Clone, Copy, Debug, Eq, PartialEq, Deserialize, Serialize)]
#[serde(rename_all = "kebab-case")]
pub enum Backend {
    Metal,
    Vulkan,
    Direct3d12,
    Wgpu,
}

impl Backend {
    /// Use the build target OS, not the desktop's GPU vendor.
    pub fn native_for(target_os: &str) -> Result<Self> {
        match target_os {
            "macos" => Ok(Self::Metal),
            "linux" => Ok(Self::Vulkan),
            "windows" => Ok(Self::Direct3d12),
            _ => bail!("No native GS build backend for target OS {target_os}"),
        }
    }

    pub fn name(self) -> &'static str {
        match self {
            Self::Metal => "metal",
            Self::Vulkan => "vulkan",
            Self::Direct3d12 => "direct3d12",
            Self::Wgpu => "wgpu",
        }
    }

    /// Component availability is independent of the complete AOT game host.
    pub(crate) fn require_component_builder(
        self,
        target_os: &str,
        target_arch: &str,
    ) -> Result<()> {
        if target_os == "linux"
            && matches!(target_arch, "aarch64" | "x86_64")
            && self == Self::Vulkan
        {
            return Ok(());
        }
        if target_os == "windows" && target_arch == "x86_64" && self == Self::Direct3d12 {
            return Ok(());
        }
        self.require_builder(target_os, target_arch)
    }

    /// Fail before staging when a game platform has no builder. Never fall back.
    pub(crate) fn require_builder(self, target_os: &str, target_arch: &str) -> Result<()> {
        ensure!(
            target_os == "macos"
                && target_arch == "aarch64"
                && matches!(self, Self::Metal | Self::Wgpu),
            "GS/{} build is not implemented for {target_arch}-{target_os}; no fallback selected",
            self.name()
        );
        Ok(())
    }

    pub(crate) fn require_direct_builder(self, os: &str, arch: &str) -> Result<()> {
        ensure!(
            (os == "linux" && matches!(arch, "aarch64" | "x86_64") && self == Self::Vulkan)
                || (os == "macos" && arch == "aarch64" && self == Self::Metal)
                || (os == "windows" && arch == "x86_64" && self == Self::Direct3d12),
            "Direct ISO GS/{} build is not implemented for {arch}-{os}; no fallback selected",
            self.name()
        );
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn target_policy_does_not_imply_available_builder() -> Result<()> {
        for (os, expected) in [
            ("macos", Backend::Metal),
            ("linux", Backend::Vulkan),
            ("windows", Backend::Direct3d12),
        ] {
            let backend = Backend::native_for(os)?;
            assert_eq!(backend, expected);
            assert_eq!(
                backend.require_builder(os, "aarch64").is_ok(),
                os == "macos"
            );
        }
        for arch in ["aarch64", "x86_64"] {
            assert!(
                Backend::Vulkan
                    .require_component_builder("linux", arch)
                    .is_ok()
            );
            assert!(Backend::Vulkan.require_builder("linux", arch).is_err());
        }
        assert!(
            Backend::Wgpu
                .require_component_builder("linux", "x86_64")
                .is_err()
        );
        assert!(
            Backend::Vulkan
                .require_component_builder("linux", "riscv64")
                .is_err()
        );

        assert!(
            Backend::Direct3d12
                .require_component_builder("windows", "x86_64")
                .is_ok()
        );
        assert!(
            Backend::Direct3d12
                .require_component_builder("windows", "aarch64")
                .is_err()
        );
        assert!(
            Backend::Direct3d12
                .require_builder("windows", "x86_64")
                .is_err()
        );
        assert!(
            Backend::Direct3d12
                .require_direct_builder("windows", "x86_64")
                .is_ok()
        );
        assert!(Backend::native_for("android").is_err());
        assert!(Backend::Metal.require_builder("linux", "aarch64").is_err());
        assert!(Backend::Metal.require_builder("macos", "x86_64").is_err());
        assert!(Backend::Wgpu.require_builder("macos", "aarch64").is_ok());
        assert_eq!(
            serde_json::to_string(&Backend::Direct3d12)?,
            "\"direct3d12\""
        );
        Ok(())
    }
}
