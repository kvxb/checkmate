use serde::Deserialize;
use tree_sitter::{Parser, Tree};

#[derive(Debug, Deserialize)]
pub struct CheckstyleReport {
    #[serde(rename = "file", default)]
    pub files: Vec<FileReport>,
}

#[derive(Debug, Deserialize)]
pub struct FileReport {
    #[serde(rename = "name", default)]
    pub name: String,
    #[serde(rename = "error", default)]
    pub errors: Vec<ErrorEntry>,
}

#[derive(Debug, Deserialize, Clone)]
pub struct ErrorEntry {
    #[serde(rename = "line", default)]
    pub line: u32,

    #[serde(rename = "column", default)]
    pub column: u32,

    #[serde(rename = "message", default)]
    pub message: String,

    #[serde(rename = "source", default)]
    pub source: String,
}

pub fn parse_xml(xml_content: &str) -> Result<CheckstyleReport, String> {
    serde_xml_rs::from_str(xml_content).map_err(|e| e.to_string())
}

pub fn parse_java_source(source_code: &str) -> Result<Tree, String> {
    let mut parser = Parser::new();

    parser
        .set_language(tree_sitter_java::language())
        .map_err(|e| format!("Failed to load language: {}", e))?;

    parser
        .parse(source_code, None)
        .ok_or_else(|| "Failed to parse code".to_string())
}
