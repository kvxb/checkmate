use crate::parser::ErrorEntry;
use tree_sitter::Tree;

pub fn fix_line_length(code: String, _tree: &Tree, error: &ErrorEntry) -> String {
    let mut lines: Vec<String> = code.lines().map(|s| s.to_string()).collect();
    let line_index = (error.line - 1) as usize;

    if line_index >= lines.len() {
        return code;
    }

    let bad_line = &lines[line_index];
    let is_comment = is_line_comment(bad_line);

    // Safety check: only split if actually long
    if bad_line.len() <= 100 {
        return code;
    }

    // 1. Define the soft limit (we try to split before column 90)
    let limit = 90;

    // 2. Call the helper function
    let split_pos = find_split_point(bad_line, limit);

    if split_pos == 0 {
        println!("  [Skipped] No safe comma, dot, or operator found to split line.");
        return code;
    }

    let new_line = if is_comment {
        let (indent, comment_body) = split_comment_line(bad_line);

        let part1 = &comment_body[..=split_pos];
        let part2 = &comment_body[split_pos + 1..];

        format!("{}//{}\n{}//{}", indent, part1, indent, part2.trim_start())
    } else {
        // Determine the character at the split position
        let split_char = bad_line[split_pos..].chars().next().unwrap();

        // If it's a comma, we leave it on the top line.
        // If it's an operator (+, -, ., etc), we push it to the next line.
        let (part1, part2) = if split_char == ',' {
            (&bad_line[..=split_pos], &bad_line[split_pos + 1..])
        } else {
            (&bad_line[..split_pos], &bad_line[split_pos..])
        };

        let indent = get_leading_whitespace(bad_line);
        // We trim_end() part1 to ensure we don't leave trailing whitespace
        // before the newline, which is another common checkstyle error.
        format!("{}\n{}{}", part1.trim_end(), indent, part2.trim_start())
    };

    lines[line_index] = new_line;

    lines.join("\n")
}

fn split_comment_line(line: &str) -> (&str, &str) {
    let trimmed = line.trim_start();
    let indent_len = line.len() - trimmed.len();
    let indent = &line[..indent_len];

    let comment_body = trimmed.strip_prefix("//").unwrap_or(trimmed).trim_start();

    (indent, comment_body)
}

fn find_split_point(line: &str, limit: usize) -> usize {
    let safe_limit = limit.min(line.len());
    let search_range = &line[..safe_limit];

    // We scan backwards from the limit towards the start.
    // .rev() iterates backwards. .enumerate() gives us the index.
    for (offset, c) in search_range.chars().rev().enumerate() {
        // Calculate the actual index in the original line string
        let real_index = safe_limit - 1 - offset;

        // Check if the character is a "Splitter"
        // We allow Comma, Plus, Minus, Asterisk, Slash, and Dot
        if c == ',' || c == '+' || c == '-' || c == '*' || c == '/' || c == '.' {
            // Safety check: Don't split at index 0 (start of line)
            if real_index > 0 {
                return real_index;
            }
        }
    }

    0 // No splitter found
}

// TODO add support for /**/ type comment
// maybe use an already made tool ? or nah its good practice
fn is_line_comment(line: &str) -> bool {
    line.trim_start().starts_with("//")
}

fn get_leading_whitespace(line: &str) -> &str {
    // .find() searches for the first character that matches a condition.
    // Condition: |c: char| !c.is_whitespace()
    // Translation: "Find the first character that is NOT a space or tab."
    match line.find(|c: char| !c.is_whitespace()) {
        Some(i) => {
            // If we found a letter at position `i`,
            // the whitespace is everything before it (0 to i).
            &line[..i]
        }
        None => {
            // If we didn't find any letters (the line is empty or all spaces),
            // just return the whole line.
            line
        }
    }
}
