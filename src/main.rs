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

use std::collections::HashMap;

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

    let full_xml_string = checker::generate_checkstyle_file(&path, &rules);

    // println!("\n--- Raw XML Preview ---");
    // println!("{:.500}...", report_xml);

    let report: parser::CheckstyleReport =
        parser::parse_xml(&full_xml_string).expect("Failed to parse Checkstyle XML");

    let mut error_map: HashMap<String, Vec<parser::ErrorEntry>> = HashMap::new();

    for file in report.files {
        let simple_name = extract_filename(&file.name);
        error_map.insert(simple_name, file.errors);
    }

    for java_file in crawler::find_java_files(&path) {
        // 1. Extract the filename from the PathBuf
        //    .file_name() gives us the filename (e.g. "Database.java")
        //    .to_str() converts it to readable text
        //    .unwrap() gets the text out of the "Option" box
        //    .to_string() makes it an owned String to match our HashMap
        let file_name = java_file
            .file_name()
            .and_then(|n| n.to_str())
            .unwrap()
            .to_string();

        // 2. Use the new 'file_name' variable here
        if let Some(errors) = error_map.get(&file_name) {
            if errors.is_empty() {
                continue;
            }
            println!("Fixing {} with {} errors", file_name, errors.len());

            let source_code = match std::fs::read_to_string(&java_file) {
                Ok(t) => t,
                Err(e) => {
                    eprintln!("Could not read file {:?}: {}", java_file, e);
                    continue;
                }
            };

            let tree = match parser::parse_java_source(&source_code) {
                Ok(t) => t,
                Err(e) => {
                    eprintln!("Failed to parse {}: {}", file_name, e);
                    continue;
                }
            };

            println!("Applying fixes");

            let fixed_code = rules::apply_fixes(source_code, &tree, errors);

            match std::fs::write(&java_file, fixed_code) {
                Ok(_) => println!("saved changes to {}", file_name),
                Err(e) => eprintln!("failed to write to {:?}: {}", java_file, e),
            }

            // let root_node = tree.root_node();
            // println!("Tree structure preview: {:.200}...", root_node.to_sexp());
        }
    }

    println!("Done!");
}

fn extract_filename(full_path: &str) -> String {
    use std::path::Path;
    let path = Path::new(full_path);
    path.file_name()
        .unwrap_or_default()
        .to_string_lossy()
        .to_string()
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
