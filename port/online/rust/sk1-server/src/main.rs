//! The dedicated server of the PC port's online play: `sk1-server [ip:port | :port]`.

#![forbid(unsafe_code)]

use sk1net::server::{ServerConfig, parse_bind, run};

fn main() {
    let argument = std::env::args().nth(1);
    let Some(bind) = parse_bind(argument.as_deref()) else {
        eprintln!("usage: sk1-server [ip:port | ip | :port]");
        std::process::exit(2);
    };
    let build = sk1net::build();
    build.install();
    if let Err(error) = run(&ServerConfig { bind, build }) {
        eprintln!("sk1-server: {error}");
        std::process::exit(1);
    }
}
