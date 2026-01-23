use crate::parser::ErrorEntry;
use crate::rules::util::extract_message_spotlight;
use regex::Regex;
use tree_sitter::Tree;

pub fn fix_whitespace_after_check(code: String, _: &Tree, error: &ErrorEntry) -> String {
    let mut line: Vec<String> = code.lines().map(|s| s.to_string()).collect();

    let line_index = (error.line - 1) as usize;
    let character = extract_message_spotlight(&error.message);

    match character {
        Some("if") => {
            line[line_index] = fix_if(&line[line_index]);
        }
        _ => {
            println!("didnt match character in whitespace error file");
        }
    }
    line.join("\n")
}

fn fix_if(s: &str) -> String {
    let re = Regex::new(r"\b(if|for|while)\(").unwrap();
    re.replace_all(s, "$1 (").to_string()
}
