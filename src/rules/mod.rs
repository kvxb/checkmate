pub mod string_rules;
pub mod tree_rules;
use crate::parser::ErrorEntry;
use tree_sitter::Tree;

// 1. IMPORT THE NEW RULE
// We import the function we just wrote so we can use it down below
use crate::rules::string_rules::line_length::fix_line_length;

pub fn apply_fixes(source_code: String, tree: &Tree, errors: &[ErrorEntry]) -> String {
    let mut fixed_code = source_code;

    let mut sorted_errors = errors.to_vec();
    sorted_errors.sort_by(|a, b| b.line.cmp(&a.line));

    for error in sorted_errors {
        // 2. ADD THE NEW CHECK
        if error.source.contains("LineLengthCheck") {
            fixed_code = fix_line_length(fixed_code, &tree, &error);
        }
    }

    fixed_code
}
