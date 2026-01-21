// generate the checkstyle errors

use std::process::Command;
use std::path::{Path};

pub fn generate_checkstyle_file(target_dir: &Path, rules_path: &Path) -> String {
    let source_code = target_dir.join("src").join("main").join("java");
    let tool_path = "tools/checkstyle.jar";

    let output = Command::new("java")
        .arg("-jar")
        .arg(tool_path)
        .arg("-c")
        .arg(rules_path)
        .arg("-f").arg("xml")
        .arg(source_code)
        .output()
        .expect("Failed to run checkstyle process");

    String::from_utf8_lossy(&output.stdout).to_string()
}
