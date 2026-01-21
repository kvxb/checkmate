pub mod checker;
pub mod cli;
pub mod crawler;
pub mod fixer;
pub mod parser;
pub mod rules;

use clap::Parser;
use cli::Args;
use std::io::{self, Write};
use std::path::PathBuf;

fn main() {
    let args = Args::parse();

    let path = match args.path {
        Some(p) => p,
        None => get_user_input(),
    };

    if !path.exists() {
        eprintln!("Error: the path {:?} does not exist", path);
        std::process::exit(1);
    }

    let rule_path = crawler::find_xml_file(&path);

    let rules = match rule_path {
        Some(p) => {
            println!("Found file {:?}", p);
            p
        }
        None => {
            eprintln!("Could not find file");
            std::process::exit(1);
        }
    };

    let report_xml = checker::generate_checkstyle_file(&path, &rules);

    println!("\n--- Raw XML Preview ---");
    println!("{:.500}...", report_xml);
}

fn get_user_input() -> PathBuf {
    print!("Path to homework: ");
    io::stdout().flush().unwrap();
    let mut input = String::new();
    io::stdin()
        .read_line(&mut input)
        .expect("Failed to read Line");
    PathBuf::from(input.trim())
}
