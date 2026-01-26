use crate::parser::ErrorEntry;
use tree_sitter::{Node, Tree};

pub fn fix_whitespace_around_check(code: String, tree: &Tree, error: &ErrorEntry) -> String {
    let root = tree.root_node();

    let target_node = get_node_at_line(root, error.line);
    code
}

fn get_node_at_line(node: Node, target_line: u32) -> Option<Node> {
    //                      ^^^^ fără & și fără lifetime
    let target_row = (target_line - 1) as usize;

    if node.start_position().row == target_row {
        return Some(node);
        //          ^^^^ fără *
    }

    let mut cursor = node.walk();
    for child in node.children(&mut cursor) {
        if child.start_position().row <= target_row && child.end_position().row >= target_row {
            if let Some(found) = get_node_at_line(child, target_line) {
                //                                 ^^^^^ fără &
                return Some(found);
            }
        }
    }

    None
}
