pub mod cli;
pub mod checker;
pub mod parser;
pub mod fixer;
pub mod rules; 

use clap::Parser;
use cli::Args;
use std::io::{self, Write};
use std::path::PathBuf;

fn main() {
    let args = Args::parse();

    let path = match args.path {
        Some(p) => p,
        None => get_user_input()
    };

    if !path.exists() {
        eprintln!("Error: the path {:?} does not exist", path);
        std::process::exit(1);
    }
}

fn get_user_input() -> PathBuf {
    print!("Path to homework: ");
    io::stdout().flush().unwrap();
    let mut input = String::new();
    io::stdin().read_line(&mut input).expect("Failed to read Line");
    PathBuf::from(input.trim())
}
