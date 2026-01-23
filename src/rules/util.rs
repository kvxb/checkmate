pub fn extract_message_spotlight(message: &str) -> Option<&str> {
    if let Some(first_word) = message.split_whitespace().next() {
        let keyword = first_word.trim_matches(|c: char| !c.is_alphabetic());

        if !keyword.is_empty() {
            return Some(keyword);
        }
    }
    None
}
