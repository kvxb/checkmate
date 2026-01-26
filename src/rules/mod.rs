pub mod string_rules;
pub mod tree_rules;
pub mod util;
use crate::parser::ErrorEntry;
use tree_sitter::Tree;

use crate::rules::string_rules::line_length::fix_line_length;
use crate::rules::string_rules::whitespace_after::fix_whitespace_after_check;
use crate::rules::tree_rules::whitespace_around::fix_whitespace_around_check;

pub fn apply_fixes(source_code: String, tree: &Tree, errors: &[ErrorEntry]) -> String {
    let mut fixed_code = source_code;

    let mut sorted_errors = errors.to_vec();
    sorted_errors.sort_by(|a, b| b.line.cmp(&a.line));

    for error in sorted_errors {
        if error.source.contains("LineLengthCheck") {
            fixed_code = fix_line_length(fixed_code, &tree, &error);
        } else if error.source.contains("WhitespaceAfterCheck") {
            fixed_code = fix_whitespace_after_check(fixed_code, &tree, &error);
        }
    }

    fixed_code
}
