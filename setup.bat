# Git Setup for SimonK C Port
# Run this command first: Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass

# Initialize Git repository
git init

# Create .gitignore
echo "# Build outputs
build/
*.hex
*.eep
*.elf
*.o
*.d
*.lst
*.lss
*.map
*.sym
*.a

# Editor files
.vscode/
*.swp
*.swo
.DS_Store
Thumbs.db
*.kate-swp

# Debug files
*.gdb

# Backup files
*~
*.bak

# OS files
.DS_Store
Thumbs.db
desktop.ini" > .gitignore

# Add and commit
git add .
git commit -m "Initial commit: SimonK ESC firmware C port"

# Display next steps
echo ""
echo "Git repository initialized!"
echo ""
echo "Next steps:"
echo "1. Create repo on GitHub: simonk-esc-c-port"
echo "2. Run:"
echo ""
echo "git remote add origin https://github.com/TomFLV/simonk-esc-c-port.git"
echo "git branch -M main"
echo "git push -u origin main"
