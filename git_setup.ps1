# Git Setup Script for SimonK C Port
# This script initializes the Git repository and prepares for GitHub upload

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "SimonK ESC C Port - Git Setup" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Navigate to project directory
Set-Location $PSScriptRoot

# Initialize Git repository
Write-Host "Initializing Git repository..." -ForegroundColor Yellow
git init

# Create .gitignore
Write-Host "Creating .gitignore..." -ForegroundColor Yellow
@"
# Build outputs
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
desktop.ini
"@ | Out-File -FilePath ".gitignore" -Encoding UTF8

# Add all files
Write-Host "Staging files..." -ForegroundColor Yellow
git add .

# Create initial commit
Write-Host "Creating initial commit..." -ForegroundColor Yellow
git commit -m "Initial commit: SimonK ESC firmware C port

Complete C language port of SimonK BLDC ESC firmware with full documentation.

Features:
- 2,790+ lines of fully-commented C code
- 7 comprehensive header files
- Complete hardware abstraction
- Professional build system (Makefile)
- Extensive documentation (README.md)
- Type-safe data structures
- Modular architecture

Target: ATmega328P @ 10MHz (Schulze 40.160 ESC)

Includes:
- Motor control (6-step commutation, BEMF sensing)
- PWM generation (high-frequency)
- RC pulse input (standard PWM, oneshot125)
- EEPROM management (auto-calibration)
- Safety features (LVC, timeout, watchdog)

Framework complete - ready for implementation."

Write-Host ""
Write-Host "========================================" -ForegroundColor Green
Write-Host "Git repository initialized!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green
Write-Host ""
Write-Host "Next steps:" -ForegroundColor Yellow
Write-Host "1. Create a new repository on GitHub named 'simonk-esc-c-port'"
Write-Host "2. Run these commands:" -ForegroundColor Cyan
Write-Host ""
Write-Host "   git remote add origin https://github.com/TomFLV/simonk-esc-c-port.git" -ForegroundColor White
Write-Host "   git branch -M main" -ForegroundColor White
Write-Host "   git push -u origin main" -ForegroundColor White
Write-Host ""
Write-Host "Press any key to exit..." -ForegroundColor Gray
$null = $Host.UI.RawUI.ReadKey("NoEcho,IncludeKeyDown")
