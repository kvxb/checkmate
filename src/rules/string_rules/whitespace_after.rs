use crate::parser::ErrorEntry;
use crate::rules::util::extract_message_spotlight;
use regex::Regex;
use tree_sitter::Tree;

pub fn fix_whitespace_after_check(code: String, _: &Tree, error: &ErrorEntry) -> String {
    let mut lines: Vec<String> = code.lines().map(|s| s.to_string()).collect();
    let line_index = (error.line - 1) as usize;

    if line_index >= lines.len() {
        return code;
    }

    let character = extract_message_spotlight(&error.message);
    let current_line = &mut lines[line_index];

    // Logica modificata:
    // Daca avem un caracter specific, aplicam fix-ul specific.
    // Daca character este None (nu l-am putut extrage), aplicam TOATE fix-urile posibile pentru aceasta regula.
    match character {
        Some("if") => *current_line = fix_if(current_line),
        Some("for") => *current_line = fix_for(current_line),
        Some("while") => *current_line = fix_while(current_line),
        Some(";") | Some("&apos;;&apos;") | Some("';'") => *current_line = fix_semicolon(current_line),
        
        // Cazul tau: Spotlight este None
        None => {
            // Aplicam toate fix-urile secvential. 
            // Regex-urile sunt safe, daca nu gasesc pattern-ul, nu modifica linia.
            let mut temp_line = current_line.clone();
            temp_line = fix_semicolon(&temp_line);
            temp_line = fix_if(&temp_line);
            temp_line = fix_for(&temp_line);
            temp_line = fix_while(&temp_line);
            *current_line = temp_line;
        },
        
        Some(unknown) => {
            println!("Unmatched Spotlight: '{}' in line: {}", unknown, current_line);
        }
    }

    lines.join("\n")
}

fn fix_semicolon(s: &str) -> String {
    // Cauta punct si virgula urmat IMEDIAT de un caracter care NU este spatiu (\S)
    // Exemplu: "text;//" -> match pe ";" si "/"
    let re = Regex::new(r";(\S)").unwrap(); 
    // Inlocuieste cu "; " + caracterul gasit.
    // Rezultat: "text; //"
    re.replace_all(s, "; $1").to_string()
}

fn fix_if(s: &str) -> String {
    let re = Regex::new(r"\b(if)\(").unwrap();
    re.replace_all(s, "$1 (").to_string()
}

fn fix_for(s: &str) -> String {
    let re = Regex::new(r"\b(for)\(").unwrap();
    re.replace_all(s, "$1 (").to_string()
}

fn fix_while(s: &str) -> String {
    let re = Regex::new(r"\b(while)\(").unwrap();
    re.replace_all(s, "$1 (").to_string()
}
