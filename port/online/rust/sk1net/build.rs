//! The build's version and secret (`crypto::Build`). The version is `port/online/server-version.txt`'s, the game's and the
//! server's alike; the secret is SHA-256 of the release secret and the version when `SK8_ONLINE_RELEASE_SECRET` names
//! one, else of a development key and the version. The client and the server of one version and secret are the same
//! build; any other is refused.

use sha2::{Digest, Sha256};
use std::fmt::Write as _;

const VERSION_FILE: &str = "../../server-version.txt";

fn main() {
    println!("cargo:rerun-if-env-changed=SK8_ONLINE_RELEASE_SECRET");
    println!("cargo:rerun-if-changed={VERSION_FILE}");
    let text = std::fs::read_to_string(VERSION_FILE).unwrap_or_else(|error| panic!("port/online/server-version.txt could not be read: {error}"));
    let version = text.trim();
    assert!(
        (1..=32).contains(&version.len()) && version.bytes().all(|byte| byte.is_ascii_graphic()),
        "port/online/server-version.txt holds one version, such as 1.0.1"
    );
    let key = std::env::var("SK8_ONLINE_RELEASE_SECRET").unwrap_or_else(|_| "sk8pcport online development".to_owned());
    let digest = Sha256::new().chain_update(key.trim().as_bytes()).chain_update(b"\0").chain_update(version.as_bytes()).finalize();
    let hex = digest.iter().fold(String::with_capacity(64), |mut hex, byte| {
        let _ = write!(hex, "{byte:02x}");
        hex
    });
    println!("cargo:rustc-env=SK1NET_VERSION={version}");
    println!("cargo:rustc-env=SK1NET_BUILD_SECRET={hex}");
}
