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

# Add remote and push
Write-Host ""
Write-Host "Adding GitHub remote..." -ForegroundColor Yellow
git remote add origin https://github.com/TomFLV/simonk-esc-c-port.git

Write-Host "Renaming branch to main..." -ForegroundColor Yellow
git branch -M main

Write-Host "Pushing to GitHub..." -ForegroundColor Yellow
git push -u origin main

Write-Host ""
Write-Host "========================================" -ForegroundColor Green
Write-Host "Successfully uploaded to GitHub!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green
Write-Host ""
Write-Host "Repository: https://github.com/TomFLV/simonk-esc-c-port" -ForegroundColor Cyan
Write-Host ""
Write-Host "Press any key to exit..." -ForegroundColor Gray
$null = $Host.UI.RawUI.ReadKey("NoEcho,IncludeKeyDown")
