use std::fs;
use std::path::{Path, PathBuf};

pub fn find_xml_file(root: &Path) -> Option<PathBuf> {
    let entries = fs::read_dir(root).ok()?;

    for entry in entries {
        let entry = entry.ok()?;
        let path = entry.path();

        if path.is_dir() {
            if let Some(found) = find_xml_file(&path) {
                return Some(found);
            }
        } else {
            if let Some(name) = path.file_name() {
                if name == "checkstyle.xml" {
                    return Some(path);
                }
            }
        }
    }
    None
}

pub fn find_java_files(root: &Path) -> Vec<PathBuf> {
    let mut found_files = Vec::new(); // Create an empty bag to hold files
    let path = root.join("src").join("main").join("java");

    // Helper to do the actual searching (this allows us to pass the 'bag' around)
    search_recursive(&path, &mut found_files);

    found_files
}

// This is a private helper function
fn search_recursive(dir: &Path, accumulator: &mut Vec<PathBuf>) {
    // Try to read the directory. If it fails (permission denied, etc), just stop.
    let entries = match fs::read_dir(dir) {
        Ok(e) => e,
        Err(_) => return,
    };

    for entry in entries {
        let entry = match entry {
            Ok(e) => e,
            Err(_) => continue, // Skip bad entries
        };

        let path = entry.path();

        if path.is_dir() {
            // If it's a folder, look inside it (Recursion)
            search_recursive(&path, accumulator);
        } else {
            // If it's a file, check if it ends with .java
            if let Some(extension) = path.extension() {
                if extension == "java" {
                    // Add it to our list!
                    accumulator.push(path);
                }
            }
        }
    }
}
