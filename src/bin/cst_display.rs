use std::env;
use std::fs;
use tree_sitter::{Parser, Tree, Node};

fn print_tree(node: Node, source: &str, depth: usize) {
    let indent = "  ".repeat(depth);
    
    // Get node type
    let node_type = node.kind();
    
    // Get position info
    let start = node.start_position();
    let end = node.end_position();
    let start_byte = node.start_byte();
    let end_byte = node.end_byte();
    
    // Get node text
    let node_text = &source[start_byte..end_byte];
    
    // Clean up text for display (replace newlines, truncate)
    let display_text: String = node_text
        .chars()
        .map(|c| if c == '\n' { ' ' } else { c })
        .collect();
    
    let display_text = if display_text.len() > 50 {
        format!("{}...", &display_text[..47])
    } else {
        display_text
    };
    
    // Check if named
    let named_marker = if node.is_named() { "" } else { "[UNNAMED] " };
    
    // Print node info
    print!("{}{}{} ", indent, named_marker, node_type);
    print!("[{}, {}] - [{}, {}] ", 
           start.row, start.column, 
           end.row, end.column);
    print!("bytes: [{}-{}]", start_byte, end_byte);
    
    if !display_text.is_empty() && display_text != " " {
        print!(" text: \"{}\"", display_text);
    }
    println!();
    
    // Print all children (including unnamed ones)
    let mut cursor = node.walk();
    for child in node.children(&mut cursor) {
        print_tree(child, source, depth + 1);
    }
}

fn main() -> Result<(), Box<dyn std::error::Error>> {
    let args: Vec<String> = env::args().collect();
    
    if args.len() != 2 {
        eprintln!("Usage: {} <java-file>", args[0]);
        std::process::exit(1);
    }
    
    let filepath = &args[1];
    
    // Read the source file
    let source_code = fs::read_to_string(filepath)?;
    
    // Create parser
    let mut parser = Parser::new();
    
    // Set language to Java
    let language = tree_sitter_java::language();
    parser.set_language(language)?;
    
    // Parse the source
    let tree = parser.parse(&source_code, None)
        .ok_or("Failed to parse")?;
    
    // Get root node
    let root_node = tree.root_node();
    
    println!("=== Complete CST for: {} ===", filepath);
    println!("Source length: {} bytes", source_code.len());
    println!();
    
    // Print the entire tree
    print_tree(root_node, &source_code, 0);
    
    Ok(())
}

