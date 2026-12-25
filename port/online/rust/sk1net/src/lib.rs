//! Online play of the PC port of Skate: a dedicated server in the role of EA's reset servers, and
//! the game's client of it. Players exchange replay frames instead of the original's lockstep pad
//! input; the lobby, matchmaking and challenge flow follow Skate 1's `Sk8::Net` messages. See
//! `docs/online/`.

#![forbid(unsafe_code)]

pub mod client;
pub mod codec;
pub mod crypto;
pub mod frames;
pub mod hardware;
mod json;
pub mod moderation;
pub mod panel;
pub mod protocol;
pub mod range;
pub mod remote;
pub mod server;
pub mod transport;
pub mod words;

/// The version a game and its server have to share (`port/online/server-version.txt`).
pub const VERSION: &str = env!("SK1NET_VERSION");
/// [`VERSION`] ended by a zero, for the C interface.
pub const VERSION_Z: &str = concat!(env!("SK1NET_VERSION"), "\0");

/// The build this code is: the secret its build script made.
#[must_use]
pub fn build() -> crypto::Build {
    crypto::Build::from_hex(env!("SK1NET_BUILD_SECRET")).unwrap_or(crypto::Build::DEVELOPMENT)
}

#[cfg(test)]
mod tests;
