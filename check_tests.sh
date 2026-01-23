#!/bin/bash

# --- CONFIGURATION ---
ORIGINAL_DIR="/home/tudor/Code/checkmate/examples/JAVA_2_2025"

# 2. The XML configuration file
CONFIG_XML="/home/tudor/Code/checkmate/examples/JAVA_2_2025/src/test/resources/checkstyle/checkstyle.xml"

# 3. The Checkstyle Jar
CHECKSTYLE_JAR="tools/checkstyle.jar"

# --- TEST EXECUTION ---

# 1. Clean up old test folder if it exists
echo "Cleaning up..."
rm -rf temp_test_folder

# 2. Clone the homework folder
echo "Copying files to test folder..."
cp -r "$ORIGINAL_DIR" temp_test_folder

# Run Checkstyle BEFORE
java -jar "$CHECKSTYLE_JAR" -c "$CONFIG_XML" -f xml temp_test_folder/src/main > before_errors.xml
grep -q '</checkstyle>' before_errors.xml || {
    echo "Checkstyle XML incomplete (before fixer)"
    exit 1
}
BEFORE=$(grep -c '<error' before_errors.xml)
echo "   Errors found: $BEFORE"

# 4. Run your Rust Fixer
# IMPORTANT: We pass 'temp_test_folder' as an argument so main.rs finds it
echo "Running Rust Fixer..."
cargo run -- temp_test_folder


# Run Checkstyle AFTER
java -jar "$CHECKSTYLE_JAR" -c "$CONFIG_XML" -f xml temp_test_folder/src/main > after_errors.xml
grep -q '</checkstyle>' after_errors.xml || {
    echo "Checkstyle XML incomplete (after fixer)"
    exit 1
}
AFTER=$(grep -c '<error' after_errors.xml)
echo "   Errors found: $AFTER"

# 6. Result
echo ""
echo "------------------------------------------------"
echo "FINAL RESULT:"
echo "   Before: $BEFORE errors"
echo "   After:  $AFTER errors"
echo "   Fixed:  $(($BEFORE - $AFTER)) errors"
echo "------------------------------------------------"

# 7. Delete the test folder (Cleanup)
# rm -rf temp_test_folder
