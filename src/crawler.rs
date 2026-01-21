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
